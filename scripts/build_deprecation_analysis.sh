#!/bin/bash
#
# Build Deprecation Analysis Script for Lumina Desktop
# 
# Purpose: Run a full CMake build with deprecation warnings enabled
#          and capture all output for Qt5 to Qt6 migration analysis.
#
# Output: 
#   - build/deprecation_analysis.log - Full build output
#   - build/deprecation_warnings.txt - Extracted deprecation warnings only
#   - build/deprecated_functions.txt - Unique list of deprecated functions
#
# Usage: ./scripts/build_deprecation_analysis.sh [clean]
#        Pass "clean" to force a clean rebuild

set -e

# Configuration
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="${PROJECT_ROOT}/build"
LOG_FILE="${BUILD_DIR}/deprecation_analysis.log"
WARNINGS_FILE="${BUILD_DIR}/deprecation_warnings.txt"
FUNCTIONS_FILE="${BUILD_DIR}/deprecated_functions.txt"
SUMMARY_FILE="${BUILD_DIR}/deprecation_summary.txt"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}$1${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_status() {
    echo -e "${GREEN}[STATUS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Check if clean build requested
CLEAN_BUILD=false
if [ "$1" == "clean" ]; then
    CLEAN_BUILD=true
fi

print_header "Lumina Qt5 to Qt6 Deprecation Analysis Build"
echo ""
echo "Project Root: ${PROJECT_ROOT}"
echo "Build Directory: ${BUILD_DIR}"
echo "Log File: ${LOG_FILE}"
echo ""

# Create build directory if needed
if [ ! -d "${BUILD_DIR}" ]; then
    print_status "Creating build directory..."
    mkdir -p "${BUILD_DIR}"
fi

# Clean build if requested
if [ "$CLEAN_BUILD" = true ]; then
    print_status "Cleaning build directory..."
    rm -rf "${BUILD_DIR:?}/"*
fi

cd "${BUILD_DIR}"

# Initialize log file
echo "Lumina Deprecation Analysis Build Log" > "${LOG_FILE}"
echo "======================================" >> "${LOG_FILE}"
echo "Date: $(date)" >> "${LOG_FILE}"
echo "System: $(uname -a)" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"

# Check for required tools
print_status "Checking build prerequisites..."

if ! command -v cmake &> /dev/null; then
    print_error "cmake is not installed"
    exit 1
fi

if ! command -v make &> /dev/null; then
    print_error "make is not installed"
    exit 1
fi

# Log cmake version
CMAKE_VERSION=$(cmake --version | head -n1)
echo "CMake Version: ${CMAKE_VERSION}" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"

# Configure CMake with deprecation warnings
print_header "Configuring CMake Build"

# CMake flags to enable deprecation warnings
# -DQT_DISABLE_DEPRECATED_BEFORE=0 ensures all deprecated APIs are visible
# -Wdeprecated enables deprecation warnings in GCC/Clang
CMAKE_FLAGS=(
    "-DCMAKE_BUILD_TYPE=Debug"
    "-DCMAKE_CXX_FLAGS=-Wall -Wextra -Wdeprecated -Wdeprecated-declarations"
    "-DCMAKE_C_FLAGS=-Wall -Wextra -Wdeprecated -Wdeprecated-declarations"
    "-DQT_DISABLE_DEPRECATED_BEFORE=0x050000"
)

echo "CMake Configuration:" >> "${LOG_FILE}"
echo "Flags: ${CMAKE_FLAGS[*]}" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"
echo "--- CMAKE CONFIGURE OUTPUT ---" >> "${LOG_FILE}"

print_status "Running cmake configure..."
if cmake "${CMAKE_FLAGS[@]}" "${PROJECT_ROOT}" 2>&1 | tee -a "${LOG_FILE}"; then
    print_status "CMake configuration successful"
else
    print_error "CMake configuration failed. Check ${LOG_FILE} for details."
    exit 1
fi

echo "" >> "${LOG_FILE}"
echo "--- END CMAKE CONFIGURE OUTPUT ---" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"

# Build the project
print_header "Building Project with Deprecation Warnings"

# Determine number of parallel jobs
JOBS=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
print_status "Building with ${JOBS} parallel jobs..."

echo "--- BUILD OUTPUT ---" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"

# Run make and capture all output (stdout and stderr)
# Use VERBOSE=1 to see full compiler commands
print_status "Starting build (this may take several minutes)..."
if make -j"${JOBS}" VERBOSE=1 2>&1 | tee -a "${LOG_FILE}"; then
    print_status "Build completed successfully"
    BUILD_SUCCESS=true
else
    print_warning "Build completed with errors (warnings still captured)"
    BUILD_SUCCESS=false
fi

echo "" >> "${LOG_FILE}"
echo "--- END BUILD OUTPUT ---" >> "${LOG_FILE}"
echo "" >> "${LOG_FILE}"

# Extract deprecation warnings
print_header "Extracting Deprecation Warnings"

print_status "Parsing log file for deprecation warnings..."

# Extract lines containing deprecation-related warnings
# Common patterns:
# - "deprecated" (general deprecation)
# - "Qt5" (Qt-specific deprecation notes)
# - "QT_DEPRECATED" (Qt deprecated macros)
# - "warning:" lines that mention deprecated
grep -i -E "(deprecated|obsolete|QT_DEPRECATED|Q_DECL_DEPRECATED)" "${LOG_FILE}" \
    | grep -v "^--" \
    | sort -u > "${WARNINGS_FILE}" 2>/dev/null || true

WARN_COUNT=$(wc -l < "${WARNINGS_FILE}" 2>/dev/null || echo "0")
print_status "Found ${WARN_COUNT} lines with deprecation mentions"

# Extract unique deprecated function/class names
print_status "Extracting deprecated function names..."

# Try to extract function names from warning messages
# Patterns like: 'functionName' is deprecated, warning: 'ClassName::method' is deprecated
grep -oE "'[A-Za-z_][A-Za-z0-9_:]*'" "${WARNINGS_FILE}" \
    | tr -d "'" \
    | sort -u > "${FUNCTIONS_FILE}" 2>/dev/null || true

# Also look for Qt-specific deprecated APIs
grep -oE "Q[A-Za-z]+::[A-Za-z_]+" "${WARNINGS_FILE}" \
    | sort -u >> "${FUNCTIONS_FILE}" 2>/dev/null || true

# Remove duplicates
sort -u "${FUNCTIONS_FILE}" -o "${FUNCTIONS_FILE}" 2>/dev/null || true

FUNC_COUNT=$(wc -l < "${FUNCTIONS_FILE}" 2>/dev/null || echo "0")
print_status "Identified ${FUNC_COUNT} unique deprecated identifiers"

# Generate summary report
print_header "Generating Summary Report"

{
    echo "Lumina Qt5 to Qt6 Deprecation Analysis Summary"
    echo "=============================================="
    echo ""
    echo "Generated: $(date)"
    echo "Build Status: $([ "$BUILD_SUCCESS" = true ] && echo "SUCCESS" || echo "COMPLETED WITH ERRORS")"
    echo ""
    echo "Statistics:"
    echo "  Total deprecation-related lines: ${WARN_COUNT}"
    echo "  Unique deprecated identifiers: ${FUNC_COUNT}"
    echo ""
    echo "Output Files:"
    echo "  Full build log: ${LOG_FILE}"
    echo "  Deprecation warnings: ${WARNINGS_FILE}"
    echo "  Deprecated functions: ${FUNCTIONS_FILE}"
    echo ""
    echo "=============================================="
    echo "Deprecated Identifiers Found:"
    echo "=============================================="
    echo ""
    if [ -s "${FUNCTIONS_FILE}" ]; then
        cat "${FUNCTIONS_FILE}"
    else
        echo "(No specific identifiers extracted)"
    fi
    echo ""
    echo "=============================================="
    echo "File-by-File Warning Count:"
    echo "=============================================="
    echo ""
    # Count warnings per file
    grep -oE "[^ ]+\.(cpp|h|hpp|c):[0-9]+" "${WARNINGS_FILE}" 2>/dev/null \
        | cut -d: -f1 \
        | sort \
        | uniq -c \
        | sort -rn \
        | head -50 || echo "(No file-specific warnings found)"
    echo ""
} > "${SUMMARY_FILE}"

print_status "Summary report saved to ${SUMMARY_FILE}"

# Display summary
print_header "Analysis Complete"
echo ""
cat "${SUMMARY_FILE}"
echo ""
print_status "Full analysis files available in: ${BUILD_DIR}"
echo ""
echo "Next Steps:"
echo "  1. Review ${WARNINGS_FILE} for all deprecation warnings"
echo "  2. Review ${FUNCTIONS_FILE} for deprecated APIs to update"
echo "  3. Use ${LOG_FILE} for full context of any warning"
echo ""

if [ "$BUILD_SUCCESS" = true ]; then
    exit 0
else
    exit 1
fi
