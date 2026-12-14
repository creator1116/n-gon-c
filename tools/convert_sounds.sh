#!/bin/sh
# downpour's rain3 is an m4a (AAC), which the port has no decoder for; this makes the mp3 that sound.c reads in its place
# (turn 432). 96 kb/s stereo at the source's 44.1 kHz; n-gon plays it at volume 0.125 or less. Needs ffmpeg.
set -e
cd "$(dirname "$0")/../assets/sounds"
ffmpeg -y -loglevel error -i "8mb.video-ggm-Jd62jXAH.m4a" -codec:a libmp3lame -b:a 96k "8mb.video-ggm-Jd62jXAH.mp3"
ls -l "8mb.video-ggm-Jd62jXAH.mp3"
