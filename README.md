# Gen5w image compressor
This tool can Compress & Decompress images for the HMC and KIA Gen5w headunits, so modifed image files can be pushed to the headunit to customize its appearance.
## Building
The project uses [CMake](https://cmake.org).
```shell
cmake -B build
cmake --build build
```
The executable is then available as `build/g5wIC`.
## Usage
#### Decompression
The ASTC image files on the headunit are split into `.header` and compressed, unreadable `.lz4` files. One is the original header, while the other is a weirdly compressed `lz4` file.
The following command decompresses and combines the `testfile.png.astc.header` & `testfile.png.astc.lz4` files into a new `testfile.png`:
```shell
g5wIC --decompress testfile.png.astc
```
#### Compression
To compress a PNG image for use in the headunit, the script creates the `testfile.png.astc.header` & `testfile.png.astc.lz4` files from a source with this command:
```shell
g5wIC --compress testfile.png
```
Existing files with these names are overwritten. The image is (for now) always compressed with a 4x4 block size.

You can modify the output filename(s) with `--output`.
## How it works
The Gen5w stores most images for the `new2.0` & `eco3.0` UI as a `.astc.header` & a `.astc.lz4` file. 

The header is simply the original ASTC Header uncompressed. The lz4 file is stored with `\tENJOYTOOLS\t` and the file size before the header. I found this tutorial snippet implementing the custom header and actually decompressing the headunit files successfully: https://gist.github.com/edp1096/a791c659b0da4473c4139a9297f77dab.

LZ4 **1.10.0** has byte-accurate decompression & compression for the most files, this is implemented.