# look.sh <name>: one picture of the simulator window (both eyes), half size
cd "$(dirname "$0")"; ffmpeg -y -loglevel error -f gdigrab -framerate 30 -draw_mouse 0 -offset_x 0 -offset_y 0 -video_size 3440x1440 -i desktop -frames:v 1 -vf scale=1720:-1 -q:v 4 "$1.jpg"
