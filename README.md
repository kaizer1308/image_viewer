# Image Viewer

simple image viewer in pure c++ for windows. no external libs needed, just win32 and gdi+.

## build

```
msbuild ImageViewer.sln /p:Configuration=Release /p:Platform=x64
```

output goes to `bin\Release\ImageViewer.exe`

## run

just double click the exe or drag an image onto it. you can also run from terminal:
```
.\bin\Release\ImageViewer.exe "path\to\image.jpg"
```

## controls

- **arrow keys** - prev/next image in folder
- **scroll wheel** - zoom
- **click + drag** - pan around
- **F** - fit to window
- **0** - reset zoom
- **Ctrl+O** - open file
- **Esc** - quit

supports jpg, png, bmp, gif, tiff, ico

## tests

```
.\bin\Release\ImageViewerTests.exe
```

22 tests, all passing
