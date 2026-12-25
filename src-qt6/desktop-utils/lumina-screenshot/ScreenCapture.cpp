//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
#include "ScreenCapture.h"

#include <QGuiApplication>
#include <QPainter>
#include <QDebug>

#include <cstdlib>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>

#include <wayland-client.h>
#include "ext-image-capture-source-v1-client-protocol.h"
#include "ext-image-copy-capture-v1-client-protocol.h"

// ---- registry listener ----
static void globalAdded(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t){
  static_cast<ScreenCapture*>(data)->registryGlobal(registry, name, interface);
}
static void globalRemoved(void *, wl_registry *, uint32_t){
}
static const wl_registry_listener registryListener = { globalAdded, globalRemoved };

// ---- capture session listener: the compositor says which buffers it accepts ----
static void sessionBufferSize(void *data, ext_image_copy_capture_session_v1 *, uint32_t width, uint32_t height){
  ScreenCapture *capture = static_cast<ScreenCapture*>(data);
  capture->bufferWidth = width;
  capture->bufferHeight = height;
}
static void sessionShmFormat(void *data, ext_image_copy_capture_session_v1 *, uint32_t format){
  static_cast<ScreenCapture*>(data)->shmFormats << format;
}
static void sessionDmabufDevice(void *, ext_image_copy_capture_session_v1 *, wl_array *){
}
static void sessionDmabufFormat(void *, ext_image_copy_capture_session_v1 *, uint32_t, wl_array *){
}
static void sessionDone(void *data, ext_image_copy_capture_session_v1 *){
  static_cast<ScreenCapture*>(data)->sessionDone = true;
}
static void sessionStopped(void *data, ext_image_copy_capture_session_v1 *){
  static_cast<ScreenCapture*>(data)->sessionStopped = true;
}
static const ext_image_copy_capture_session_v1_listener sessionListener = {
  sessionBufferSize, sessionShmFormat, sessionDmabufDevice, sessionDmabufFormat, sessionDone, sessionStopped
};

// ---- frame listener: the copy is finished, or failed ----
static void frameTransform(void *, ext_image_copy_capture_frame_v1 *, uint32_t){
}
static void frameDamage(void *, ext_image_copy_capture_frame_v1 *, int32_t, int32_t, int32_t, int32_t){
}
static void framePresentationTime(void *, ext_image_copy_capture_frame_v1 *, uint32_t, uint32_t, uint32_t){
}
static void frameReady(void *data, ext_image_copy_capture_frame_v1 *){
  static_cast<ScreenCapture*>(data)->frameReady = true;
}
static void frameFailed(void *data, ext_image_copy_capture_frame_v1 *, uint32_t){
  static_cast<ScreenCapture*>(data)->frameFailed = true;
}
static const ext_image_copy_capture_frame_v1_listener frameListener = {
  frameTransform, frameDamage, framePresentationTime, frameReady, frameFailed
};

//The Qt image format with the same memory layout as a Wayland shared-memory format (on little endian
// machines). Format_Invalid for a format this class does not handle.
static QImage::Format imageFormat(uint32_t shmFormat){
  switch(shmFormat){
    case WL_SHM_FORMAT_XRGB8888: return QImage::Format_RGB32;
    case WL_SHM_FORMAT_ARGB8888: return QImage::Format_ARGB32_Premultiplied;
    case WL_SHM_FORMAT_XBGR8888: return QImage::Format_RGBX8888;
    case WL_SHM_FORMAT_ABGR8888: return QImage::Format_RGBA8888_Premultiplied;
    default: return QImage::Format_Invalid;
  }
}

//An unnamed file of the given size for a shared-memory buffer. Returns -1 on failure.
static int createSharedFile(size_t size){
  QByteArray name = qgetenv("XDG_RUNTIME_DIR");
  if(name.isEmpty()){ name = "/tmp"; }
  name.append("/lumina-screenshot-XXXXXX");
  int fd = mkstemp(name.data());
  if(fd < 0){ return -1; }
  unlink(name.constData()); //the file lives on until the descriptor is closed
  if(ftruncate(fd, off_t(size)) != 0){ close(fd); return -1; }
  return fd;
}

// ---- ScreenCapture ----
ScreenCapture::ScreenCapture(){
  display = 0; queue = 0; registry = 0; shm = 0; sourceManager = 0; captureManager = 0;
  bufferWidth = bufferHeight = 0;
  sessionDone = sessionStopped = frameReady = frameFailed = false;
  //Public Qt API for the Wayland connection (Qt 6.5 and newer)
  QNativeInterface::QWaylandApplication *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
  if(wayland == 0){ errorText = "Not running as a Wayland client"; return; }
  display = wayland->display();
  //Everything this class creates reports to this queue, apart from the queue Qt uses
  queue = wl_display_create_queue(display);
  wl_display *wrapper = static_cast<wl_display*>( wl_proxy_create_wrapper(display) );
  wl_proxy_set_queue(reinterpret_cast<wl_proxy*>(wrapper), queue);
  registry = wl_display_get_registry(wrapper);
  wl_proxy_wrapper_destroy(wrapper);
  wl_registry_add_listener(registry, &registryListener, this);
  wl_display_roundtrip_queue(display, queue); //wait for the list of globals
  if(!isAvailable()){ errorText = "The compositor does not offer screen capture (ext-image-copy-capture-v1)"; }
}

ScreenCapture::~ScreenCapture(){
  if(captureManager != 0){ ext_image_copy_capture_manager_v1_destroy(captureManager); }
  if(sourceManager != 0){ ext_output_image_capture_source_manager_v1_destroy(sourceManager); }
  if(shm != 0){ wl_shm_destroy(shm); }
  if(registry != 0){ wl_registry_destroy(registry); }
  if(queue != 0){ wl_event_queue_destroy(queue); }
}

void ScreenCapture::registryGlobal(wl_registry *reg, uint32_t name, const char *interface){
  if(strcmp(interface, wl_shm_interface.name) == 0){
    shm = static_cast<wl_shm*>( wl_registry_bind(reg, name, &wl_shm_interface, 1) );
  }else if(strcmp(interface, ext_output_image_capture_source_manager_v1_interface.name) == 0){
    sourceManager = static_cast<ext_output_image_capture_source_manager_v1*>(
        wl_registry_bind(reg, name, &ext_output_image_capture_source_manager_v1_interface, 1) );
  }else if(strcmp(interface, ext_image_copy_capture_manager_v1_interface.name) == 0){
    captureManager = static_cast<ext_image_copy_capture_manager_v1*>(
        wl_registry_bind(reg, name, &ext_image_copy_capture_manager_v1_interface, 1) );
  }
}

bool ScreenCapture::isAvailable() const {
  return (shm != 0 && sourceManager != 0 && captureManager != 0);
}

QImage ScreenCapture::capture(QScreen *screen, bool withCursor){
  errorText.clear();
  if(!isAvailable()){ errorText = "Screen capture is not available"; return QImage(); }
  QNativeInterface::QWaylandScreen *waylandScreen = screen->nativeInterface<QNativeInterface::QWaylandScreen>();
  if(waylandScreen == 0 || waylandScreen->output() == 0){ errorText = "The screen has no Wayland output"; return QImage(); }

  //1: ask for a capture session of this output, and wait for the buffer size and formats it accepts
  bufferWidth = bufferHeight = 0;
  shmFormats.clear();
  sessionDone = sessionStopped = frameReady = frameFailed = false;
  ext_image_capture_source_v1 *source = ext_output_image_capture_source_manager_v1_create_source(sourceManager, waylandScreen->output());
  uint32_t options = withCursor ? uint32_t(EXT_IMAGE_COPY_CAPTURE_MANAGER_V1_OPTIONS_PAINT_CURSORS) : 0;
  ext_image_copy_capture_session_v1 *session = ext_image_copy_capture_manager_v1_create_session(captureManager, source, options);
  ext_image_copy_capture_session_v1_add_listener(session, &sessionListener, this);
  while(!sessionDone && !sessionStopped){
    if(wl_display_dispatch_queue(display, queue) < 0){ sessionStopped = true; }
  }

  //Pick the first format this class can turn into an image
  uint32_t format = 0;
  QImage::Format qtFormat = QImage::Format_Invalid;
  for(int i=0; i<shmFormats.length() && qtFormat == QImage::Format_Invalid; i++){
    format = shmFormats[i];
    qtFormat = imageFormat(format);
  }

  QImage result;
  if(sessionStopped){ errorText = "The compositor stopped the capture"; }
  else if(bufferWidth == 0 || bufferHeight == 0){ errorText = "The compositor gave no buffer size"; }
  else if(qtFormat == QImage::Format_Invalid){ errorText = "The compositor offers no pixel format this program can read"; }
  else{
    //2: a shared-memory buffer of that size, for the compositor to copy the screen into
    int stride = int(bufferWidth) * 4;
    size_t size = size_t(stride) * size_t(bufferHeight);
    int fd = createSharedFile(size);
    void *memory = (fd >= 0) ? mmap(0, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    if(memory == MAP_FAILED){
      errorText = "Could not create the shared memory for the picture";
      if(fd >= 0){ close(fd); }
    }else{
      wl_shm_pool *pool = wl_shm_create_pool(shm, fd, int32_t(size));
      wl_buffer *buffer = wl_shm_pool_create_buffer(pool, 0, int32_t(bufferWidth), int32_t(bufferHeight), stride, format);
      //3: one frame: attach the buffer, ask for all of it, and wait for "ready" or "failed"
      ext_image_copy_capture_frame_v1 *frame = ext_image_copy_capture_session_v1_create_frame(session);
      ext_image_copy_capture_frame_v1_add_listener(frame, &frameListener, this);
      ext_image_copy_capture_frame_v1_attach_buffer(frame, buffer);
      ext_image_copy_capture_frame_v1_damage_buffer(frame, 0, 0, int32_t(bufferWidth), int32_t(bufferHeight));
      ext_image_copy_capture_frame_v1_capture(frame);
      while(!frameReady && !frameFailed && !sessionStopped){
        if(wl_display_dispatch_queue(display, queue) < 0){ frameFailed = true; }
      }
      if(frameReady){
        //Copy the pixels out of the shared memory before it is released
        QImage shared(static_cast<const uchar*>(memory), int(bufferWidth), int(bufferHeight), stride, qtFormat);
        result = shared.copy();
      }else{
        errorText = "The compositor could not copy the screen";
      }
      ext_image_copy_capture_frame_v1_destroy(frame);
      wl_buffer_destroy(buffer);
      wl_shm_pool_destroy(pool);
      munmap(memory, size);
      close(fd);
    }
  }
  ext_image_copy_capture_session_v1_destroy(session);
  ext_image_capture_source_v1_destroy(source);
  wl_display_flush(display);
  return result;
}

QImage ScreenCapture::captureAll(bool withCursor){
  const QList<QScreen*> screens = QGuiApplication::screens();
  if(screens.isEmpty()){ errorText = "No screens"; return QImage(); }
  if(screens.length() == 1){ return capture(screens.first(), withCursor); }
  //Several screens: paint each picture where its screen sits in the layout
  QRect whole;
  for(QScreen *screen : screens){ whole = whole.united(screen->geometry()); }
  QImage result(whole.size(), QImage::Format_RGB32);
  result.fill(Qt::black);
  QPainter painter(&result);
  for(QScreen *screen : screens){
    QImage picture = capture(screen, withCursor);
    if(picture.isNull()){ return QImage(); }
    //A scaled screen is captured at its pixel size: draw it into its layout rectangle
    painter.drawImage(screen->geometry().translated(-whole.topLeft()), picture);
  }
  return result;
}
