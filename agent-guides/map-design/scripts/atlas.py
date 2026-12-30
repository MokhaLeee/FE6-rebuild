#!/usr/bin/env python3
"""从 MapAsset01 渲染拼接图鉴。每条记录用 / 分行，数字是十进制 metatile。"""
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
IMAGES = HERE.parent / "references" / "MapAsset01" / "images"
SOURCE = HERE.parents[2] / "contents" / "tileset" / "MapAsset01"
FONT = "/usr/share/fonts/opentype/noto/NotoSansCJK-{}.ttc"
SAMPLES = """
grass 草地 先确定色块轮廓，再铺边缘
平原底纹|同一明度内换笔触，留出完整的战斗空间。|98 131 165 100 132/164 99 130 162 67/133 163 66 98 131
浅草尖端|看 14 如何起笔，46 如何收窄到一点。|66 133 14 99 132/162 44 6 135 75/98 113 114 80 137/131 46 720 46 100
斜向过渡|沿对角线错开边缘，避免矩形色块。|71 66 67 130 162/6 82 77 98 99/114 38 73 75 132/67 113 6 80 100/162 102 167 107 133
林间空地|从上方延入浅草，左右留出不同宽度的深草。|132 44 38 6 6 114/784 785 102 114 81 98/130 66 100 108 103 164/165 99 131 782 133 720

road 道路 观察黄土的宽度与走向
横向小径|337 接直线，198 与 231 分别把路引向南北。|132 99 163 395 67/98 198 337 231 130/198 231 98 720 164
由宽变窄|两列合成一条路。向下侧移半格后收尾。|98 144 176 163/130 296 205 99/165 236 265 132/100 131 238 66
斜路与折弯|按两行一起读，内弯和外弯在相邻格完成。|130 395 67 132 163/165 328 203 131 99/720 236 265 100 164/99 163 230 327 203/162 130 164 234 235
三向岔口|上方窄路汇入横路，两侧向南转出。|131 99 366 132 163/165 198 177 199 100/208 231 67 230 209

forest 森林 先拼完整树冠，再调整林缘
单株与空隙|720 和 782 可单放。中间留出草地供单位穿过。|99 720 162 100/130 67 132 782/782 164 98 131
横向与纵向|784 右接 785，783 下接 815。注意树冠的底边。|131 162 99 132 783/99 784 785 164 815/67 130 164 132 100
折角林缘|882 向下接 944，再向右转到 785。|99 132 163 720/784 882 132 164/67 944 785 98/163 130 100 131
不对称林团|913 接上方树干，914 下方还要接 815。|131 162 99 783 100/720 100 784 913 882/98 66 67 944 914/164 132 130 98 815

shore 湖岸 沿水面追踪岸线的两端
北岸与两侧|先看 55 和 54 的水线，再看两侧如何逐渐收窄。|132 99 164 67/119 55 54 117/125 213 244 124/123 276 245 122
南岸与转角|84、86 承接水面，左右用不同长度的斜角收边。|125 213 244 124/23 84 86 22/98 131 163 100
内凹的岬角|87 从下方切入水面。124 与 25 包住半岛。|213 245 244 277 212/276 213 87 245 244/245 124 163 25 277/26 99 132 130 27
斜岸与落差|水面向左下延伸，岸线在两行之间错位。|164 99 131 119 55/130 119 55 277 87/55 277 87 22 100/86 24 132 165 67

ridge 山脉 先连明暗面，最后补山脚
山脚小丘|684 和 685 可在平原与高山间留出缓坡。|99 782 132 684 653/163 130 685 98 132/100 131 165 67 782
山脊向东延伸|观察左下方的山脚和向右延伸的背阴面。|685 684 559 715 715/67 67 684 559 525/131 99 162 720 559
峰顶与背坡|上下两行一起拼，避免把暗面截成孤立方块。|587 588 512 428 582 522/559 525 587 512 615 616/99 559 524 587 514 578/132 98 559 525 587 588
东界收束|右边贴地图边界，山脚逐行退向东北。|685 684 559 715 524/783 66 132 684 495/815 164 99 66 495/98 131 720 685 495/720 163 132 99 559

building 建筑 从事件格向外铺设道路
城门前的缓冲|916 是制压点，门下用 208 接向东侧的宽路。|851 852 853 66 67/883 884 885 131 99/915 916 917 198 209/165 208 145 401 199/782 130 238 230 231
村庄正面|872 是访问格，下一行接路。保留完整的围墙。|132 807 808 809 99/165 839 840 841 131/98 871 872 873 67/162 198 177 199 100/208 231 99 230 209
村口侧转|从门下偏向右侧，避免让路从侧墙穿入。|807 808 809 99/839 840 841 133/871 872 873 66/165 328 203 131/720 236 265 100/99 163 230 231
民居旁的小径|804 与 805 各占一格。让民居落在小路一侧。|132 804 163 395 99/98 198 337 231 131/208 231 99 805 67
"""


def render(page, section, atlas, lut):
	header, *rows = section.splitlines()
	key, title, caption = header.split()
	canvas = Image.new("RGB", (1392, 1024), "#f4f1e8")
	draw = ImageDraw.Draw(canvas)
	ink = "#183c36"
	teal = "#20756b"

	def label(x, y, s, size, color=ink, bold=False, anchor="lm"):
		font = ImageFont.truetype(FONT.format("Bold" if bold else "Regular"), size, index=2)
		draw.text((x, y), s, fill=color, font=font, anchor=anchor)

	label(42, 52, f"{page:02}   {title}", 38, bold=True)
	label(270, 54, caption, 23, teal)
	label(1350, 54, "FE6   /   MapAsset01", 21, anchor="rm")
	for i, row in enumerate(rows):
		name, note, matrix = row.split("|")
		grid = [list(map(int, line.split())) for line in matrix.split("/")]
		w, h = len(grid[0]), len(grid)
		x, y = 36 + i % 2 * 670, 104 + i // 2 * 430
		draw.rounded_rectangle((x, y, x+649, y+411), 14, "#fffefa")
		label(x+24, y+37, "ABCD"[i] + "    " + name, 25, bold=True)
		label(x+24, y+79, note, 18)
		step = 48
		for r, line in enumerate(grid):
			for c, n in enumerate(line):
				if len(line) != w or not 0 <= n < 1024 or not lut[n]:
					raise ValueError((name, r, c, n))
				u, v = n % 32 * 16, n // 32 * 16
				block = atlas.crop((u, v, u+16, v+16))
				dx, dy = (2*c-w)*step//2, (2*r-h)*step//2
				canvas.paste(block.resize((step, step), Image.Resampling.NEAREST),
					     (x+166+dx, y+252+dy))
				a, b = x+484+dx, y+252+dy
				draw.rectangle((a,b,a+46,b+46), "#edf3ec" if lut[n] == 1 else "#f8ecd4")
				label(a+23, b+15, str(n), 17, bold=True, anchor="mm")
				label(a+23, b+35, f"{lut[n]:02X}", 13, teal, anchor="mm")
	label(42, 989, "左图  ×3     /     右表上行  地砖编号（十进制）     下行  地形 ID（十六进制）", 18)
	label(1350, 989, "浅绿  平原       浅黄  其他地形", 18, teal, anchor="rm")
	canvas.save(IMAGES / (key + ".png"))


if __name__ == "__main__":
	IMAGES.mkdir(exist_ok=True)
	atlas = Image.open(SOURCE / "ConfImg.png").convert("RGB")
	source = (SOURCE / "TsaConf.c").read_text()
	body = source.split(".terrain = {", 1)[1].split("}", 1)[0]
	lut = list(map(int, re.findall(r"\d+", body)))
	if len(lut) != 1024:
		raise ValueError("Expected 1024 terrain entries")
	for page, section in enumerate(SAMPLES.strip().split("\n\n"), 1):
		render(page, section, atlas, lut)
