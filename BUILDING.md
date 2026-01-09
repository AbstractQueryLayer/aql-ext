# Building AQL Extension

## Prerequisites

- PHP source code (this extension is in ext/aql/)
- Build tools (gcc, make, autoconf, etc.)

## Build Instructions

### Option 1: Build as Shared Extension (Recommended)

```bash
# Navigate to extension directory
cd /path/to/php-src/ext/aql

# Prepare build system
phpize

# Configure
./configure

# Build
make

# Install (may need sudo)
make install
```

### Option 2: Build with PHP Core

```bash
# From php-src root directory
cd /path/to/php-src

# Regenerate configure if needed
./buildconf --force

# Configure PHP with AQL
./configure --enable-aql [other options...]

# Build
make

# Install
make install
```

### Option 3: Windows Build

```cmd
cd C:\path\to\php-src

buildconf

configure --enable-aql [other options...]

nmake
```

## Enable Extension

### For Shared Build

Add to `php.ini`:

```ini
extension=aql.so
```

Or on Windows:

```ini
extension=aql.dll
```

### Verify Installation

```bash
php -m | grep aql
```

Should output:

```
aql
```

Check extension info:

```bash
php --ri aql
```

Output:

```
aql

AQL support => enabled
AQL version => 0.1.0

Directive => Local Value => Master Value
aql.enabled => 1 => 1
```

## Testing

Run the test suite:

```bash
cd /path/to/php-src/ext/aql
make test
```

Or specific test:

```bash
php run-tests.php tests/001-basic.phpt
```

## Troubleshooting

### phpize not found

Install php-dev package:

```bash
# Debian/Ubuntu
sudo apt-get install php-dev

# RHEL/CentOS
sudo yum install php-devel

# macOS with Homebrew
brew install php
```

### Build errors

Make sure you have all required tools:

```bash
# Debian/Ubuntu
sudo apt-get install build-essential autoconf automake libtool

# RHEL/CentOS
sudo yum groupinstall "Development Tools"
sudo yum install autoconf automake libtool
```

### Extension not loading

Check PHP error log and verify:

1. Extension file exists in PHP extension directory
2. Extension is enabled in php.ini
3. No syntax errors in extension code

```bash
# Find extension directory
php -i | grep extension_dir

# Check if file exists
ls -la $(php -r "echo ini_get('extension_dir');")/ | grep aql
```

## Development Mode

For development, rebuild quickly:

```bash
cd /path/to/php-src/ext/aql

# Clean previous build
make clean

# Rebuild
make

# Copy to extension directory (adjust path as needed)
cp modules/aql.so $(php-config --extension-dir)/
```

## Debug Build

Build with debug symbols:

```bash
./configure --enable-debug
make
```

Or add to CFLAGS:

```bash
CFLAGS="-g -O0" ./configure
make
```
