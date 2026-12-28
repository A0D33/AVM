#!/usr/bin/env python3

"""Vid565 RGB565 delta + RLE encoder.

Each frame is a list of tokens covering 160 x 120 pixels:
  00cccccc cccccccc            skip c unchanged pixels
  10cccccc cccccccc  p1..pc    c literal pixels follow
  11cccccc cccccccc  color     fill c pixels with one color
The video ends with 0xFFFF where a frame would start.

After that you can change ./example/Bad-Apple/d320 to use another video
"""
import argparse
import struct
import subprocess
import sys

VID_W, VID_H = 160, 120
PIXELS = VID_W * VID_H
FPS = 30

LITERAL = 0x8000
FILL = 0xC000
END_VIDEO = 0xFFFF
MAX_COUNT = 16000   # keeps any token different from END_VIDEO
MIN_FILL = 3

def same_color(cur, pos):
  end = pos + 1
  limit = min(PIXELS, pos + MAX_COUNT)
  while end < limit and cur[end] == cur[pos]:
    end += 1
  return end - pos

def encode_frame(prev, cur, out):
  pos = 0
  while pos < PIXELS:
    start = pos
    if prev[pos] == cur[pos]:
      while pos < PIXELS and pos - start < MAX_COUNT and prev[pos] == cur[pos]:
        pos += 1
      out.append(pos - start)
      continue

    run = same_color(cur, pos)
    if run >= MIN_FILL:
      out += (FILL | run, cur[pos])
      pos += run
      continue

    while (     pos < PIXELS
            and pos - start < MAX_COUNT
            and prev[pos] != cur[pos]
            and same_color(cur, pos) < MIN_FILL
          ):
      pos += 1
    out.append(LITERAL | (pos - start))
    out += cur[start:pos]

def main():
  parser = argparse.ArgumentParser(description="Vid565 encoder")
  parser.add_argument("input")
  parser.add_argument("output")
  parser.add_argument("--mono", action="store_true", help="threshold to pure black and white")
  args = parser.parse_args()

  filters = f"fps={FPS},scale={VID_W}:{VID_H}"
  if args.mono:
    filters += ",format=gray,lut=y='if(gt(val,127),255,0)'"

  command = [
    "ffmpeg",
    "-v", "error", "-i", args.input, "-vf", filters, "-an", "-pix_fmt",
    "rgb565le", "-f", "rawvideo", "pipe:1"
  ]

  prev = [None] * PIXELS   # the first frame is fully "changed"
  frames = size = 0
  with subprocess.Popen(command, stdout=subprocess.PIPE) as process:
    with open(args.output, "wb") as output:
      while len(raw := process.stdout.read(PIXELS * 2)) == PIXELS * 2:
        cur = list(struct.unpack(f"<{PIXELS}H", raw))
        tokens = []
        encode_frame(prev, cur, tokens)
        size += output.write(struct.pack(f"<{len(tokens)}H", *tokens))
        prev = cur
        frames += 1
      size += output.write(struct.pack("<H", END_VIDEO))

  if process.returncode:
    sys.exit(1)
  print(f"{frames} frames, {size / 1024 / 1024:.2f} MiB")

if __name__ == "__main__":
    main()
