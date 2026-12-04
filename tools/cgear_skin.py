import sys, pathlib, struct, copy, io
from PIL import Image, ImageOps, ImageFilter

class Bitmap:
    def __init__(self, data:list[tuple]):
        self.pixels = [ Pixel(*channels) for channels in data ]

    def __bytes__(self) -> bytes:
        return b"".join(map(bytes, self.pixels))

    def __getitem__(self, idx):
        return self.pixels[idx]

class Pixel:
    def __init__(self, r, g, b, a):
        self.red = r
        self.green = g
        self.blue = b
        self.alpha = a

    def __eq__(self, other) -> bool:
        assert isinstance(other, Pixel)
        return self.alpha == other.alpha and self.red == other.red and self.green == other.green and self.blue == other.blue

    def __bytes__(self) -> bytes:
        return struct.pack("<I", int(self))

    def __int__(self) -> int:
        return (self.red << 16) | (self.green << 8) | self.blue

# HEAVILY references github.com/kuroppoi/bw-skin-editor
# All credit to the creator kuroppoi and their code, which I transcribed to Python
class CGearBg:
    @staticmethod
    def toBGR555(color):
        red = color >> 16 & 0xFF
        green = color >> 8 & 0xFF
        blue = color & 0xFF
        return (red >> 3) | (green >> 3 << 5) | (blue >> 3 << 10)

    class Tile:
        WIDTH  = 8
        HEIGHT = 8
        SIZE   = WIDTH * HEIGHT

        def __init__(self):
            self.pixels = [0] * self.SIZE

        def set_pixel(self, idx, plt_idx):
            self.pixels[idx] = plt_idx

        def get_pixel(self, idx):
            return self.pixels[idx]

        def get_flip_bits(self, tile):
            equal = True
            flipX = True
            flipY = True
            flipXY = True

            for i in range(self.SIZE):
                pixel = self.get_pixel(i)
                equal &= pixel == tile.get_pixel(i)
                flipX &= pixel == tile.get_pixel((self.WIDTH * (i // self.WIDTH) + self.WIDTH) - i % self.WIDTH - 1)
                flipY &= pixel == tile.get_pixel(self.SIZE - (self.WIDTH * (i // self.WIDTH) + self.WIDTH) + i % self.WIDTH)
                flipXY &= pixel == tile.get_pixel(self.SIZE - i - 1)

                if not equal and not flipX and not flipY and not flipXY:
                    return -1
            return 0 if equal else 0x400 if flipX else 0x800 if flipY else 0xC00

    class TileMap:
        def __init__(self, size):
            self.indices = [0] * size
        
        def set_index(self, index, tile_index, flip_bits, palette_index):
            self.indices[index] = (tile_index & 0x3FF) | (flip_bits & 0xC00) | ((palette_index << 12) & 0xF000)

        def get_index_count(self):
            return len(self.indices)

        def get_index(self, idx):
            return self.indices[idx]

    class Palette:
        COLOR_COUNT = 16

        def __init__(self):
            self.colors = [0] * self.COLOR_COUNT
            self.current_index = 1

        def clear(self):
            self.colors[:] = [0] * len(self.colors)
            self.current_index = 0

        def try_add_color(self, color):
            if self.current_index > 0:
                index = self.get_color_index(color)
                if index != -1:
                    return index
            if self.current_index >= len(self.colors):
                raise ValueError("palette is too large! max: 15 colors + transparency")
            self.colors[self.current_index] = color
            self.current_index += 1
            return self.current_index - 1

        def get_color_index(self, color):
            for i in range(self.current_index):
                if self.colors[i] == color:
                    return i
            return -1

        def get_color(self, idx):
            if idx >= 0 and idx < len(self.colors):
                return self.colors[idx]
            return 0

    WIDTH  = 256
    HEIGHT = 192

    SIZE  = 0x2600

    @staticmethod
    def _optimize_tiles(tile, tile_list):
        flip_bits = -1
        tile_index = len(tile_list)
        for j in range(len(tile_list)):
            flip_bits = tile.get_flip_bits(tile_list[j])
            if flip_bits != -1:
                return j, flip_bits
        return tile_index, flip_bits

    def __init__(self, bitmap:Bitmap, *, optimize_tiles:bool = True):
        self.bitmap = bitmap

        tile_list = []
        tile_count = self.WIDTH * self.HEIGHT // self.Tile.SIZE
        palette = self.Palette()
        tile_map = self.TileMap(tile_count)

        for i in range(tile_count):
            tileX = i * self.Tile.WIDTH % self.WIDTH
            tileY = i * self.Tile.WIDTH // self.WIDTH * self.Tile.HEIGHT
            tile = self.Tile()

            for j in range(tile.SIZE):
                pixelX = tileX + j % self.Tile.WIDTH
                pixelY = tileY + j // self.Tile.WIDTH
                pixel = self.bitmap[pixelY * self.WIDTH + pixelX]
                if pixel.alpha == 0:
                    color_index = 0
                else:
                    color = int(pixel)
                    color_index = palette.try_add_color(color)
                tile.set_pixel(j, color_index)

            tile_index = len(tile_list)
            flip_bits = -1
            if optimize_tiles:
                tile_index, flip_bits = self._optimize_tiles(tile, tile_list)

            if flip_bits == -1:
                tile_list.append(tile)
                tile_map.set_index(i, tile_index, 0, 0)
            else:
                tile_map.set_index(i, tile_index, flip_bits, 0)

        if len(tile_list) > 0xFF:
            #print("len(tile_list):", len(tile_list))
            raise ValueError("tile list is too large! %d > 255" % len(tile_list))
        while len(tile_list) < 0xFF:
            tile_list.append(self.Tile())

        self.tiles = tile_list
        self.palette = palette
        self.tile_map = tile_map

    def __bytes__(self) -> bytes:
        data = io.BytesIO()
        for tile in self.tiles:
            for i in range(0, tile.SIZE, 2):
                data.write(struct.pack("<B", tile.get_pixel(i) | (tile.get_pixel(i + 1) << 4)))
        for i in range(self.palette.COLOR_COUNT):
            data.write(struct.pack("<H", self.toBGR555(self.palette.get_color(i))))
        for i in range(self.tile_map.get_index_count()):
            data.write(struct.pack("<H", self.tile_map.get_index(i)))

        data = data.getvalue()
        assert len(data) == self.SIZE
        assert self.is_cgb(data)
        return data

    # Credit to github.com/FlagBrew/PKSM-Scripts/src/universal/BWB2W2 - C-Gear Skin Changer.c
    @staticmethod
    def is_cgb(data:bytes) -> bool:
        if len(data) < 0x2600:
            return False
        for i in range(0x2001, 0x2600, 2):
            if data[i] & ~0b1100:
                return False
        return True

def iterate_compressive_convert(original:Image) -> bytes:
    step = -1
    contains_transparency = original.getextrema()[3][0] < 255
    while True:
        # Iteratively increasing compression
        step += 1
        img = copy.deepcopy(original)
        try:
            if not contains_transparency:
                img = img.convert("RGB")
                match step:
                    case 0:
                        img = img.quantize(colors = 15, method = Image.Quantize.MAXCOVERAGE, dither = Image.Dither.NONE)
                    case 1 | 2 | 3 | 4:
                        img = img.quantize(colors = 8, method = Image.Quantize.MAXCOVERAGE, dither = Image.Dither.NONE)
                    case 5:
                        img = img.quantize(colors = 6, method = Image.Quantize.MAXCOVERAGE, dither = Image.Dither.NONE)
                    case _:
                        raise Exception("failed to compress image!")
            else:
                if step >= 1:
                    img = img.quantize(colors = 8, method = Image.Quantize.FASTOCTREE, dither = Image.Dither.NONE)
                match step:
                    case 0:
                        img = img.quantize(colors = 15, method = Image.Quantize.FASTOCTREE, dither = Image.Dither.NONE)
                    case 1 | 2 | 3:
                        pass
                    case _:
                        raise Exception("failed to compress image!")
            if step >= 2:
                orig = img
                img = img.convert("RGBA" if contains_transparency else "RGB")
                img = img.filter(ImageFilter.ModeFilter(size = 3))
                if step >= 3:
                    img = img.filter(ImageFilter.MedianFilter(size = 3))
                if step >= 4:
                    width, height = img.size
                    img = img.resize(
                        (width // 2, height // 2),
                        Image.Resampling.NEAREST
                    ).resize(
                        (width, height),
                        Image.Resampling.NEAREST
                    )
                img = img.quantize(palette = orig, dither = Image.Dither.NONE)

            # Test compression level
            bitmap = Bitmap(img.convert("RGBA").get_flattened_data())
            bg = CGearBg(bitmap)
            data = bytes(bg)
            break
        except ValueError:
            continue

    return data

if __name__ == "__main__":
    assert len(sys.argv) == 3
    _, fileIn, fileOut = map(pathlib.Path, sys.argv)
    assert fileIn.exists()

    img = Image.open(fileIn).convert("RGBA")
    assert img.size == (CGearBg.WIDTH, CGearBg.HEIGHT)

    data = iterate_compressive_convert(img)
    with open(fileOut, "wb+") as file:
        file.write(data)
