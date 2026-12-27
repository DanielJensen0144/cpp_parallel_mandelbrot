#!/bin/bash

ffmpeg -framerate 50 -i frames/frame_%03d.pgm -pix_fmt yuv420p zoom.mp4
