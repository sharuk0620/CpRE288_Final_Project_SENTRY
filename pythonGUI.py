import tkinter as tk
import threading  # socket reading/sending runs in the background so the window doesn't freeze
import queue  # lets the gui and the sender thread hand commands to each other safely
import socket
import os
import numpy as np
import matplotlib
matplotlib.use("TkAgg")  # draw matplotlib charts inside the tkinter window
from matplotlib.figure import Figure
from matplotlib.patches import Circle
from matplotlib.lines import Line2D
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg



# SETTINGS
# things you might want to change live here

HOST = "192.168.1.1"   # same ip as putty
PORT = 288             # same port as putty

# what each button sends, change these to match main.c
CMD_FORWARD = "w\n"
CMD_BACKWARD = "s\n"
CMD_LEFT = "a\n"
CMD_RIGHT = "d\n"
CMD_SCAN = "m\n"
CMD_TURN_LEFT_90 = "q\n"
CMD_TURN_RIGHT_90 = "e\n"
CMD_CONTINUE = "h\n"   # keep going in auto
CMD_TOGGLE = "t\n"     # auto <-> manual
CMD_QUIT = "quit\n"

mode = "MANUAL"        # gui side copy, cybot should boot in manual
filename = "sensor-scan.txt"
# puts sensor-scan.txt in the same folder as this script
full_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), filename)

# colors
BG = "black"
FG = "lime"
PLAN_FG = "yellow"

# arena is 8 x 4 tiles, 24 in each, everything below is cm
TILE_CM = 24 * 2.54
ARENA_LONG_CM = 8 * TILE_CM
ARENA_SHORT_CM = 4 * TILE_CM
# start corner to the far corner, so the whole arena fits in the circle
ARENA_DIAG_CM = float(np.hypot(ARENA_LONG_CM, ARENA_SHORT_CM))

MAP_LIM_CM = 600       # map goes -600 to 600 in x and y
LABEL_CM = 100         # axis number every 100 cm
MAP_FIGSIZE = (6.5, 6.5)
START_HEADING_DEG = 90.0   # used until the first POS shows up

MIN_DRAW_RADIUS_CM = 3.0   # so 1 cm things are still visible on the map

# sizes are cm, they'll probably change once you measure the real ones
OBJECT_TYPES = {
    "BUMPER":   {"color": "#8b4513", "size": 17.5},   # brown
    "HOLE":     {"color": "gray",    "size": 1},
    "BOUNDARY": {"color": "yellow",  "size": 1},
    "MEDIUM":   {"color": "white",   "size": 16},
    "LARGEST":  {"color": "orange",  "size": 19},
    "SURVIVOR": {"color": "#00c000", "size": 8},      # green
}
CYBOT = {"color": "#8000ff", "size": 34}              # purple



# SHARED DATA
# everything the program keeps track of while it runs

# gui puts commands in here, sender thread pulls them out
command_queue = queue.Queue()

# every object on the map, from the bot's OBJECT lines or typed in by hand
# keys: type, x, y (plus angle for the ones from the bot)
map_objects = []

# objects from the current scan, only used for the text under the plot
scan_objects = []

# cybot on the map, cm and degrees (0 = +x, 90 = +y, CCW is positive)
robot_pose = {"x": 0.0, "y": 0.0, "h": START_HEADING_DEG}
robot_path = [(0.0, 0.0)]  # every spot the bot has been, the red line is drawn from this

# last POS exactly as c printed it
last_c = {"x": 0.0, "y": 0.0, "h": START_HEADING_DEG}

# shift applied to c's coords, only changes when you set the bot position by hand
# c's numbers get rotated by dh around (cx, cy) and moved to (gx, gy)
# (x, y) in c's numbers becomes (gx, gy) on the map, dh = how far off c's heading is
fix = {"cx": 0.0, "cy": 0.0, "gx": 0.0, "gy": 0.0, "dh": 0.0}



# WINDOW

window = tk.Tk()
window.title("CyBot Control")
window.configure(bg=BG)

# controls on the left, map on the right, each in its own frame
left = tk.Frame(window, bg=BG)
left.grid(row=0, column=0, sticky="n")  # sticky n = stick to the top
right = tk.Frame(window, bg=BG)
right.grid(row=0, column=1, sticky="nsew")
window.grid_columnconfigure(1, weight=1)  # weight=1 means the map side gets any extra width when the window is resized
window.grid_rowconfigure(0, weight=1)

# has to be made after the root window
mode_var = tk.StringVar(value="Mode: MANUAL")



# LABELS

mode_label = tk.Label(left, textvariable=mode_var, font=("Work Sans", 10),
                      bg=BG, fg=FG)
mode_label.grid(row=3, column=0)

# wraplength is about the width of the middle button so it stays centered under it
message_label = tk.Label(left, text="", font=("Times New Roman", 12), bg=BG, fg=FG,
                         wraplength=170, justify="center")
message_label.grid(row=3, column=1, sticky="ew")



# BUTTON ACTIONS
# a button click checks the mode, shows a message, and puts its command in the queue
# the sender thread (further down) is what actually sends it to the bot

def manual_command(text, cmd):
    # ignored while in auto
    if mode != "MANUAL":
        return
    message_label.config(text=text)
    command_queue.put(cmd)


# one line each, they just call manual_command with a message and the command to send
def buttonForward(): manual_command("MOVING FORWARD", CMD_FORWARD)
def buttonBackward(): manual_command("MOVING BACKWARD", CMD_BACKWARD)
def buttonLeft(): manual_command("MOVING LEFTWARD", CMD_LEFT)
def buttonRight(): manual_command("MOVING RIGHTWARD", CMD_RIGHT)
def buttonScan(): manual_command("SCANNING", CMD_SCAN)
def buttonTurnLeft90(): manual_command("TURNING 90 LEFT", CMD_TURN_LEFT_90)
def buttonTurnRight90(): manual_command("TURNING 90 RIGHT", CMD_TURN_RIGHT_90)


def buttonContinue():
    # only does something in auto
    if mode != "AUTO":
        return
    message_label.config(text="CONTINUING")
    command_queue.put(CMD_CONTINUE)


def toggleMode():
    global mode
    mode = "AUTO" if mode == "MANUAL" else "MANUAL"  # flip to whichever one it isn't
    mode_var.set(f"Mode: {mode}")
    message_label.config(text="TOGGLE")
    command_queue.put(CMD_TOGGLE)
    update_buttons()


def apply_mode(new_mode):
    # if the robot prints MODE AUTO / MODE MANUAL, believe it over our own guess
    global mode
    mode = new_mode
    mode_var.set(f"Mode: {mode}")
    update_buttons()


def on_close():
    command_queue.put(CMD_QUIT)
    window.after(500, window.destroy)   # give the sender a sec to send quit


window.protocol("WM_DELETE_WINDOW", on_close)



# BUTTONS
# 3x3 grid: turn left / forward / turn right, then left / scan / right, then toggle / backward / continue

# shared looks for the big buttons and the small gray ones
# the ** in the buttons below unpacks these into keyword arguments
btn_style = dict(width=25, height=3, bg="black", fg="red",
                 activebackground="#222222", activeforeground="red",
                 disabledforeground="#550000")
accessory_style = dict(width=16, height=2, bg="#3a3a3a", fg="red",
                       activebackground="#555555", activeforeground="red",
                       disabledforeground="#550000", font=("Arial", 9))

btn_turn_left_90 = tk.Button(left, text="TURN 90 LEFT", command=buttonTurnLeft90, **accessory_style)
btn_turn_left_90.grid(row=0, column=0)
btn_forward = tk.Button(left, text="FORWARD", command=buttonForward, **btn_style)
btn_forward.grid(row=0, column=1)
btn_turn_right_90 = tk.Button(left, text="TURN 90 RIGHT", command=buttonTurnRight90, **accessory_style)
btn_turn_right_90.grid(row=0, column=2)

btn_left = tk.Button(left, text="LEFTWARD", command=buttonLeft, **btn_style)
btn_left.grid(row=1, column=0)
btn_scan = tk.Button(left, text="SCAN", command=buttonScan, **btn_style)
btn_scan.grid(row=1, column=1)
btn_right = tk.Button(left, text="RIGHTWARD", command=buttonRight, **btn_style)
btn_right.grid(row=1, column=2)

btn_toggle = tk.Button(left, text="TOGGLE", command=toggleMode, **accessory_style)
btn_toggle.grid(row=2, column=0)
btn_backward = tk.Button(left, text="BACKWARD", command=buttonBackward, **btn_style)
btn_backward.grid(row=2, column=1)
btn_continue = tk.Button(left, text="CONTINUE", command=buttonContinue, **accessory_style)
btn_continue.grid(row=2, column=2)

manual_buttons = [btn_turn_left_90, btn_forward, btn_turn_right_90,
                  btn_left, btn_scan, btn_right, btn_backward]


def update_buttons():
    # grey out whatever doesn't work in the current mode
    manual_state = "normal" if mode == "MANUAL" else "disabled"
    auto_state = "normal" if mode == "AUTO" else "disabled"
    for b in manual_buttons:
        b.config(state=manual_state)
    btn_continue.config(state=auto_state)


update_buttons()



# SCAN PLOT (left side)
# the half circle chart of distance vs angle from the last scan

fig = Figure(figsize=(5, 4), facecolor=BG)
ax = fig.add_subplot(111, projection="polar")  # 111 = 1 row, 1 column, plot number 1. polar makes it a circle plot
canvas = FigureCanvasTkAgg(fig, master=left)  # wraps the matplotlib figure so tkinter can show it
canvas.get_tk_widget().configure(bg=BG, highlightthickness=0)
canvas.get_tk_widget().grid(row=4, column=0, columnspan=3)



# TEXT UNDER THE PLOT
# the object list and the yellow plan line

# fixed size so the window never changes height, show_objects only ever fills 10 lines
objects_box = tk.Label(left, text="", width=50, height=10, font=("Courier New", 11),
                       bg=BG, fg=FG, justify="left", anchor="nw")  # nw = text starts at the top left
objects_box.grid(row=5, column=0, columnspan=3, pady=(5, 5))


def set_objects_text(text):
    objects_box.config(text=text)


set_objects_text("Objects this scan: (no scan yet)")

plan_label = tk.Label(left, text="Plan: (none)", font=("Courier New", 12),
                      bg=BG, fg=PLAN_FG, justify="left", wraplength=480)
plan_label.grid(row=6, column=0, columnspan=3, pady=(0, 10))


def show_objects(objs):
    if not objs:
        set_objects_text("Objects this scan: 0")
        return
    # one line each and only the last 9, that's what keeps the box from growing
    shown = objs[-9:]
    first = len(objs) - len(shown) + 1  # number of the first line shown, keeps the numbering right when old ones get cut off
    head = "Objects this scan: %d" % len(objs)
    if len(objs) > 9:
        head += " (last 9 shown)"
    lines = [head]
    for i, o in enumerate(shown, start=first):
        # %.1f = one decimal place, %.0f = none
        lines.append("%d) %s x%.1f y%.1f  %.0fdeg" % (i, o["type"], o["x"], o["y"], o["angle"]))
    set_objects_text("\n".join(lines))


def show_plan(text):
    plan_label.config(text=text)


def setup_axes():
    # 0-180 half circle, green on black
    # this gets called again after every ax.clear() because clear() wipes the styling
    ax.set_facecolor(BG)
    ax.set_thetamin(0)
    ax.set_thetamax(180)
    ax.set_rmax(100)
    ax.set_rticks([20, 40, 60, 80, 100])
    ax.set_rlabel_position(-22.5)  # moves the distance numbers off the angle lines
    ax.set_xticks(np.arange(0, np.pi + .1, np.pi / 4))  # angle labels every 45 deg, polar plots use radians, the + .1 makes sure pi is included
    ax.tick_params(axis='both', which='major', labelsize=14, colors=FG)
    ax.grid(True, color=FG, alpha=0.5)
    for spine in ax.spines.values():
        spine.set_edgecolor(FG)
    ax.set_title("CyBot Sensor Scan from 0 to 180 Degrees", size=14, y=1.0, pad=-24, color=FG)  # negative pad pulls the title down inside the plot


setup_axes()
canvas.draw()



# ARENA MAP (right side)
# shows the bot, the red path line, and every object

# start point is (0,0). we don't know where in the arena it starts so the
# circle is the arena diagonal, that way the arena fits wherever it began
map_fig = Figure(figsize=MAP_FIGSIZE, facecolor=BG)
map_ax = map_fig.add_subplot(111)
map_canvas = FigureCanvasTkAgg(map_fig, master=right)
map_canvas.get_tk_widget().configure(bg=BG, highlightthickness=0)
map_canvas.get_tk_widget().pack(fill="both", expand=True, padx=10)  # fill + expand = the map takes whatever space is free


def setup_map():
    map_ax.clear()
    map_ax.set_facecolor(BG)
    lim = MAP_LIM_CM
    map_ax.set_xlim(-lim, lim)
    map_ax.set_ylim(-lim, lim)
    map_ax.set_aspect("equal")  # keeps circles round, same cm per pixel in x and y

    map_ax.add_patch(Circle((0, 0), ARENA_DIAG_CM, fill=False,
                            edgecolor=FG, linewidth=2))

    ticks = np.arange(-MAP_LIM_CM, MAP_LIM_CM + 1, LABEL_CM)  # + 1 so the last number (600) is included
    map_ax.set_xticks(ticks)
    map_ax.set_yticks(ticks)
    map_ax.tick_params(colors=FG, labelsize=8)
    map_ax.set_xlabel("x (cm)", color=FG)
    map_ax.set_ylabel("y (cm)", color=FG)
    for spine in map_ax.spines.values():
        spine.set_edgecolor(FG)
    map_ax.set_title("Arena Map (cm; red line = path, purple = CyBot)", color=FG, size=12)


def draw_map():
    # redraws the whole map from the lists above, anything that changes calls this
    setup_map()

    # where the cybot has been
    if len(robot_path) > 1:
        xs, ys = zip(*robot_path)  # zip(*...) turns the list of (x, y) points into one list of xs and one of ys
        # the nan point that SET BOT adds makes a gap in the line instead of connecting the jump
        map_ax.plot(xs, ys, color="red", linewidth=0.6, zorder=2)

    # objects, drawn at their real size centered on x,y
    seen_types = []
    for m in map_objects:
        info = OBJECT_TYPES[m["type"]]
        r = max(info["size"] / 2.0, MIN_DRAW_RADIUS_CM)  # size is the width so radius is half, the min keeps tiny ones visible
        map_ax.add_patch(Circle((m["x"], m["y"]), r, color=info["color"], zorder=3))
        if m["type"] not in seen_types:
            seen_types.append(m["type"])

    if seen_types:
        # one legend dot per type that's on the map, so the legend only lists types we've seen
        handles = [Line2D([0], [0], marker="o", linestyle="", markersize=8,
                          color=OBJECT_TYPES[t]["color"], label=t) for t in seen_types]
        leg = map_ax.legend(handles=handles, loc="upper right", facecolor=BG,
                            edgecolor=FG, labelcolor=FG, fontsize=9)
        leg.set_zorder(8)  # draws the legend on top of everything

    # the cybot itself, purple circle with a white arrow inside pointing where it's facing
    r = CYBOT["size"] / 2.0
    cx, cy, h = robot_pose["x"], robot_pose["y"], np.radians(robot_pose["h"])  # h in radians because numpy's sin/cos want radians
    map_ax.add_patch(Circle((cx, cy), r, color=CYBOT["color"], zorder=5))
    ux, uy = np.cos(h), np.sin(h)  # unit vector pointing the way the bot faces
    # tail starts a bit behind center, tip stays inside the circle
    # arrow(start x, start y, length in x, length in y)
    map_ax.arrow(cx - 0.6 * r * ux, cy - 0.6 * r * uy, 1.4 * r * ux, 1.4 * r * uy,
                 width=0.15 * r, head_width=0.6 * r, head_length=0.5 * r,
                 length_includes_head=True, color="white", zorder=6)

    map_canvas.draw()  # repaint the map with everything above


draw_map()



# OBJECT + POSITION HANDLING
# these run in the gui thread, the receiver calls them through window.after

def to_map(x, y):
    # c's coords -> map coords, no change until you set the bot position by hand
    # standard 2d rotation: rotate the point's offset from (cx, cy) by dh, then add the new anchor (gx, gy)
    a = np.radians(fix["dh"])
    vx = x - fix["cx"]  # offset from the anchor point
    vy = y - fix["cy"]
    return (fix["gx"] + vx * np.cos(a) - vy * np.sin(a),
            fix["gy"] + vx * np.sin(a) + vy * np.cos(a))


def handle_object(o):
    # plotted as given, only moved if the bot position was set by hand
    o["x"], o["y"] = to_map(o["x"], o["y"])
    map_objects.append(o)
    scan_objects.append(o)
    show_objects(scan_objects)
    draw_map()


def handle_pos(x, y, h):
    last_c["x"], last_c["y"], last_c["h"] = x, y, h
    gx, gy = to_map(x, y)
    robot_pose["x"], robot_pose["y"], robot_pose["h"] = gx, gy, (h + fix["dh"]) % 360  # % 360 keeps the heading between 0 and 360
    if (gx, gy) != robot_path[-1]:  # only add a point when the bot actually moved, [-1] is the last one
        robot_path.append((gx, gy))
    draw_map()



# MANUAL ENTRY BARS (under the map)
# top bar adds/removes objects by hand, bottom bar sets where the bot really is

def number(text):
    # float, or None if it isn't a number
    try:
        return float(text)
    except ValueError:
        return None


def add_object(t, x, y):
    map_objects.append({"type": t, "x": x, "y": y})
    manual_label.config(text="plotted %s at %.1f, %.1f" % (t, x, y))


def remove_object(t, x, y):
    # takes out the object of this type closest to x,y plus any copies on the same spot
    reach = max(OBJECT_TYPES[t]["size"] / 2.0, 3.0)
    # every object of this type close enough to the typed spot
    near = [m for m in map_objects
            if m["type"] == t and np.hypot(m["x"] - x, m["y"] - y) < reach]
    if not near:
        manual_label.config(text="no %s found near %.1f, %.1f" % (t, x, y))
        return False
    first = min(near, key=lambda m: np.hypot(m["x"] - x, m["y"] - y))  # the closest one, key tells min what to compare
    # that one plus any copies within 1 cm of it, repeat scans stack duplicates
    gone = [m for m in map_objects
            if m["type"] == t and np.hypot(m["x"] - first["x"], m["y"] - first["y"]) < 1.0]
    # go by identity, two objects can have the same numbers
    for lst in (map_objects, scan_objects):
        # keeps everything that isn't in gone. 'is' checks it's the exact same object, [:] edits the list in place
        lst[:] = [m for m in lst if not any(m is g for g in gone)]
    manual_label.config(text="removed %d %s at %.1f, %.1f" % (len(gone), t, first["x"], first["y"]))
    return True


def run_object_bar(event=None):
    # x y TYPE ADD  or  x y TYPE REMOVE
    parts = obj_bar.get().split()  # split() cuts what you typed into words
    if len(parts) != 4:
        manual_label.config(text="type it like: 120 45 BUMPER ADD")
        return
    x, y = number(parts[0]), number(parts[1])
    t, action = parts[2].upper(), parts[3].upper()  # upper() so bumper and BUMPER both work
    if x is None or y is None:
        manual_label.config(text="x and y need to be numbers")
        return
    if t not in OBJECT_TYPES:
        manual_label.config(text="type has to be one of: " + ", ".join(OBJECT_TYPES))  # joins the type names into one string
        return
    if action == "ADD":
        add_object(t, x, y)
    elif action == "REMOVE":
        if not remove_object(t, x, y):
            return
    else:
        manual_label.config(text="last word has to be ADD or REMOVE")
        return
    obj_bar.delete(0, "end")    # only clears when it worked so you can fix a typo
    show_objects(scan_objects)
    draw_map()


def run_bot_bar(event=None):
    # x y angle, or CLEAR to wipe the red line
    text = bot_bar.get().strip()
    if text.upper() == "CLEAR":
        # line starts over from wherever the bot is now
        robot_path[:] = [(robot_pose["x"], robot_pose["y"])]  # throws away the whole path and keeps just the bot's spot, [:] edits the list in place
        manual_label.config(text="red line cleared")
        bot_bar.delete(0, "end")
        draw_map()
        return
    nums = [number(p) for p in text.split()]  # each word becomes a number, or None if it wasn't one
    if len(nums) != 3 or None in nums:  # wrong number of words, or at least one wasn't a number
        manual_label.config(text="type it like: 10 5 45  (x, y, angle) or CLEAR")
        return
    x, y, h = nums
    # from here on c's numbers get shifted so the bot carries on from this spot
    fix["cx"], fix["cy"] = last_c["x"], last_c["y"]
    fix["gx"], fix["gy"] = x, y
    fix["dh"] = h - last_c["h"]  # how far off c's heading is from the one you typed
    robot_pose["x"], robot_pose["y"], robot_pose["h"] = x, y, h % 360
    robot_path.append((np.nan, np.nan))   # gap in the red line so you can see the jump
    robot_path.append((x, y))
    manual_label.config(text="bot set to %.1f, %.1f at %.1f deg" % (x, y, h))
    bot_bar.delete(0, "end")
    draw_map()


manual = tk.Frame(right, bg=BG)
# before= puts this ahead of the map when packing, otherwise a short window squeezes it off the bottom
manual.pack(side="bottom", fill="x", padx=10, pady=(0, 8), before=map_canvas.get_tk_widget())

# messages from the bars show up here, so they stay off the scan text on the left
# height=2 so the layout doesn't jump when a message appears
manual_label = tk.Label(manual, text="", font=("Times New Roman", 12), bg=BG, fg=FG,
                        wraplength=600, justify="left", anchor="w", height=2)
manual_label.pack(fill="x", pady=(0, 6))

prompt_style = dict(bg=BG, fg=FG, font=("Courier New", 10), anchor="w")
bar_style = dict(bg="#222222", fg=FG, insertbackground=FG, font=("Courier New", 12), relief="flat")

tk.Label(manual, text="X-COORD  Y-COORD  TYPE  ADD/REMOVE", **prompt_style).pack(fill="x")
obj_bar = tk.Entry(manual, **bar_style)
obj_bar.pack(fill="x", pady=(0, 8), ipady=4)  # ipady makes the bar taller
obj_bar.bind("<Return>", run_object_bar)  # pressing Enter in the bar runs the command

tk.Label(manual, text="SET BOT:  X-COORD  Y-COORD  ANGLE   or  CLEAR (erases the red line)", **prompt_style).pack(fill="x")
bot_bar = tk.Entry(manual, **bar_style)
bot_bar.pack(fill="x", ipady=4)
bot_bar.bind("<Return>", run_bot_bar)



# SCAN HANDLING
# what happens when a scan starts, ends, gets plotted, and gets saved

def reset_scan_view():
    scan_objects.clear()
    set_objects_text("Objects this scan: scanning...")
    show_plan("Plan: (waiting)")
    message_label.config(text="SCANNING")


def finish_scan(rows):
    save_scan(rows)
    plot_scan(rows)
    show_objects(scan_objects)
    message_label.config(text="SCAN COMPLETE")


def plot_scan(rows):
    # rows are (angle, raw, smoothed)
    if not rows:
        return
    angle_radians = np.radians([r[0] for r in rows])  # r[0] = the angle column, polar plots want radians
    distance = [r[2] for r in rows]  # r[2] = the smoothed distance column
    ax.clear()
    ax.plot(angle_radians, distance, color=FG, linewidth=4.0)
    setup_axes()
    canvas.draw()


def save_scan(rows):
    # just for your records, nothing reads it back
    try:
        with open(full_path, "w") as f:
            f.write("Angle Raw Smoothed\n")
            for a, r, s in rows:
                f.write("%s %s %s\n" % (a, r, s))
    except OSError:
        pass



# SOCKET THREADS
# one thread sends commands, one reads what the bot prints, so the window never freezes
# only the main gui thread should touch widgets, so these threads use window.after(0, ...)
# to ask the gui thread to do the update for them

def set_label(text):
    # only the gui thread should touch widgets, after(0, ...) asks it to run this as soon as it can
    window.after(0, lambda: message_label.config(text=text))


def sender_thread(cybot_socket):
    # only sends, never reads, so it can't get stuck
    while True:
        send_message = command_queue.get()  # waits here until a button puts a command in the queue
        try:
            cybot_socket.sendall(send_message.encode())  # encode turns the text into bytes, that's what sockets send
        except OSError:
            break
        print("Sent to server: " + send_message.strip())
        if send_message == CMD_QUIT:
            break
    try:
        cybot_socket.close()
    except OSError:
        pass


def receiver_thread(cybot_socket):
    # always listening so scans work in auto or manual
    # this thread only parses, anything that touches the gui goes through window.after
    cybot = cybot_socket.makefile("rb")  # lets us read the socket one line at a time, like a file
    scanning = False
    scan_rows = []

    def begin_scan():
        nonlocal scanning, scan_rows  # nonlocal = change the receiver's variables instead of making new ones in here
        scanning = True
        scan_rows = []
        window.after(0, reset_scan_view)

    try:
        while True:
            # each pass reads one line, then the if blocks below figure out what kind of line it is
            # the order matters, the first one that matches handles it and continues to the next line
            raw = cybot.readline()
            if raw == b"":          # connection closed
                break
            line = raw.decode(errors="ignore").strip()
            if not line:
                continue
            print(line)

            upper = line.upper()  # only used for the STARTSCAN / ENDSCAN checks
            parts = line.split()

            # robot telling us its mode
            if len(parts) == 2 and parts[0].upper() == "MODE":
                new_mode = parts[1].upper()
                if new_mode in ("AUTO", "MANUAL"):
                    # m=new_mode locks in the value right now, otherwise the lambda would use whatever new_mode
                    # is by the time it finally runs. same trick on the other lambdas below
                    window.after(0, lambda m=new_mode: apply_mode(m))
                continue

            # POS x y heading, x and y already in cm
            if parts[0] == "POS" and len(parts) >= 4:
                try:
                    px = float(parts[1])
                    py = float(parts[2])
                    ph = float(parts[3])
                except ValueError:
                    continue
                window.after(0, lambda a=px, b=py, c=ph: handle_pos(a, b, c))
                continue

            # scan start, wipes the last scan
            if "STARTSCAN" in upper:
                begin_scan()
                continue

            # scan end, save + plot (either marker works)
            if "ENDSCAN" in upper or "SCAN DONE" in upper:
                if scanning:
                    scanning = False
                    rows = list(scan_rows)  # a copy, scan_rows gets reset on the next scan
                    window.after(0, lambda r=rows: finish_scan(r))
                continue

            # OBJECT type x y angle  (not every scan prints one)
            if parts[0] == "OBJECT" and len(parts) >= 5 and parts[1] in OBJECT_TYPES:
                try:
                    obj = {"type": parts[1],
                           "x": float(parts[2]),
                           "y": float(parts[3]),
                           "angle": float(parts[4])}
                except ValueError:
                    continue
                window.after(0, lambda o=obj: handle_object(o))
                continue

            # PLAN turn 61 move 0.4   or   PLAN search turn 90
            if parts[0].upper() == "PLAN":
                if len(parts) >= 5 and parts[1].lower() == "turn" and parts[3].lower() == "move":
                    text = "Plan: turn %s deg, move %s cm" % (parts[2], parts[4])
                elif len(parts) >= 4 and parts[1].lower() == "search":
                    text = "Plan: no objects, search turn %s deg" % parts[3]
                else:
                    text = "Plan: " + " ".join(parts[1:])
                window.after(0, lambda t=text: show_plan(t))
                continue

            # other status lines from auto.c
            if parts[0].upper() in ("ARRIVED", "STUCK", "BUMP"):
                window.after(0, lambda t="Plan: " + line: show_plan(t))
                continue

            # scan data rows: angle raw smoothed
            if len(parts) == 3:
                try:
                    row = (float(parts[0]), float(parts[1]), float(parts[2]))
                except ValueError:
                    continue
                if not scanning:
                    begin_scan()    # never saw STARTSCAN, start one anyway
                scan_rows.append(row)
    except (OSError, ValueError):
        pass    # socket closed on quit


def start_connection():
    try:
        cybot_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)  # IPv4 + TCP
        cybot_socket.connect((HOST, PORT))
    except OSError as e:
        set_label("Could not connect: " + str(e))
        return
    # daemon=True so these threads die when the window closes instead of keeping the program running
    threading.Thread(target=sender_thread, args=(cybot_socket,), daemon=True).start()
    threading.Thread(target=receiver_thread, args=(cybot_socket,), daemon=True).start()


threading.Thread(target=start_connection, daemon=True).start()



# START

window.mainloop()
