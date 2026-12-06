# Changelog

All notable changes to Lulumoy Studio are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[semantic versioning](https://semver.org).

## 1.1.0 - 2026-12-06

### Added
- Convolution filter with a user-defined kernel of up to 15×15, typed in a table, with 19
  presets (Gaussian, sharpen, Laplacian, Sobel, Prewitt, Scharr, emboss, motion...),
  normalization by the kernel sum, strict convolution, absolute value, offset and border mode.
- Adaptive threshold (uniform or Gaussian local mean), on 8 and 16 bits and per channel.
- Automatic threshold level with Otsu's method in the Threshold filter.
- Edit > Channels: extract a channel, invert channels, gain and offset per channel,
  reorder channels.
- File > Save channels separately: writes R, G, B (and alpha) as grayscale images.
- "Apply to channels" boxes in the filter dialogs, to filter a single color layer; saved in
  the chain as `channels`.
- View > Histogram (Ctrl+H): histogram per channel, linear or logarithmic, with minimum,
  maximum, mean, standard deviation and median.
- Math guide pages for the new operations and the histogram.
- `ParamSpec::matrix` parameter type and `Operation::channelWise()` for modules.
- Linux installation with `cmake --install`: menu entry, icons, AppStream metadata and a
  manual page, all named after the application ID `com.donatellatech.lulumoy`.
- Chain > Apply chain to a folder: applies the current chain, or a saved one, to every
  image in a folder, with progress and cancel. Results go to a new subfolder
  `lulumoy_YYYY-MM-DD` (`_2`, `_3`... if it already exists); nothing is overwritten. Also
  from the command line with `lulumoy --apply-folder chain.cvchain folder`.
- `lulumoy --help`.
- Tests that need no display, run with `ctest`.
- winget manifests in `tools/winget/`.
- `empaquetar_windows.sh --fuentes` downloads the source code of the bundled GPL/LGPL
  libraries; the script also writes `instalador/SHA256SUMS.txt` and `dist/licenses/FUENTES.txt`.

### Changed
- Builds with OpenCV 4 and OpenCV 5 (in OpenCV 5 the `geometry` module is also linked).
- The chain view shows matrices as tables and the channel selection by name.
- README and website: donation link (Buy Me a Coffee) and updated credits.
- On Linux the core is linked into the executable instead of being installed as
  `libcvcore.so`; on Windows it is still `libcvcore.dll`.
- The window registers itself with the application ID, so the desktop shows the right icon.

## 1.0.0 - 2026-11-22

First public release.

### Image editing
- Open images and save them always as a new file (an existing file is never overwritten).
- Rotate, flip and crop.
- Affine transform (3 points) and perspective transform (4 points), with the points picked
  by mouse on the image.
- Format conversion: 8 bits, 16 bits, grayscale, color.
- Filters: Gaussian, box, median, bilateral, sharpen, Canny, threshold,
  brightness/contrast, morphology.
- Undo last step and restore the original image.

### Viewing
- Pixel rulers around the image (x axis at the top, y axis on the left, origin at the
  top-left corner), following zoom and scrolling.
- Position and value of the pixel under the mouse in the status bar.
- Pixel grid at 800 % zoom or more.
- Live preview in the parameter dialogs, showing the result or the original, with the
  crop area or the transform's source points marked on the original.

### Vectorization
- Black-and-white vectorization to SVG with live preview: fixed, Otsu or adaptive
  threshold, working resolution, noise cleanup, simplification, polygons or smooth curves.

### Command chains
- Every operation is recorded in a chain that can be saved as a `.cvchain` text file and
  applied to other images.
- Command-line modes: `--list`, `--info`, `--svg`, `--apply`, `--version`.

### Information and help
- File properties with EXIF and GPS metadata (JPEG, PNG, TIFF, WebP).
- Mathematical guide to every parameter, with MathML formulas, opened in the browser
  (F1 or the Help button of each dialog).
- About dialog and DonatellaTech mission and vision.

### Platform
- Windows (MSYS2 UCRT64) and Linux.
- English, Spanish and Italian interface; new languages are added with a text file.
- Modules in `core/modules/` register themselves and appear in the menus automatically.
- Windows installer (NSIS) and self-contained folder with the licenses of the bundled
  libraries.
- Configurable title, icon, welcome logo and message; user settings stored in the user's
  folder.

