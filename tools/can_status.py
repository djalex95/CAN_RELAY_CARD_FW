"""Show NMEA 2000 switch-bank reports on a PCAN-USB bench without sending commands."""
import argparse
import time

PGN = 127501


def decode(identifier, data):
    if (identifier >> 8) & 0x3ffff != PGN or len(data) != 8:
        return None
    values = ("off", "on", "error", "-")
    channels = " ".join(f"K{i+1}={values[(data[1] >> (2*i)) & 3]}" for i in range(4))
    return f"SA={identifier & 255} bank={data[0]} {channels}"


def main():
    import can
    parser = argparse.ArgumentParser()
    parser.add_argument("--channel", default="PCAN_USBBUS1")
    args = parser.parse_args()
    with can.Bus(interface="pcan", channel=args.channel, bitrate=250000, ignore_config=True,
                 can_filters=[dict(can_id=PGN << 8, can_mask=0x3ffff00, extended=True)]) as bus:
        print(f"{args.channel} 250 kbit/s | PGN {PGN} | Ctrl+C to stop", flush=True)
        while True:
            msg = bus.recv(5)
            if msg is None:
                print("No PGN 127501 in 5 s", flush=True)
            elif msg.is_extended_id and not (msg.is_remote_frame or msg.is_error_frame):
                report = decode(msg.arbitration_id, msg.data)
                if report:
                    print(time.strftime("%H:%M:%S"), report, flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
