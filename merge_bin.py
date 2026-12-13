# PlatformIO-Zusatzskript: erzeugt nach jedem Build zusaetzlich eine einzelne
# Firmware-Datei (textdisplay.bin, je Board im eigenen Build-Ordner), die ab
# Adresse 0x0 geflasht wird.
# Diese Datei wird fuer das Flashen im Webbrowser (ESP Web Tools / esptool-js) benutzt.
Import("env")
import os


def merge_bin(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    out = os.path.join(build_dir, "textdisplay.bin")
    images = [(addr, env.subst(path)) for addr, path in env.get("FLASH_EXTRA_IMAGES", [])]
    images.append((env.subst("$ESP32_APP_OFFSET"), os.path.join(build_dir, "firmware.bin")))
    args = []
    for addr, path in images:
        args += [addr, path]
    esptool = env.subst("$OBJCOPY")          # bei espressif32 ist das esptool
    prefix = ['"$PYTHONEXE"'] if esptool.endswith(".py") else []
    cmd = " ".join(prefix + [
        '"%s"' % esptool,
        "--chip", env.BoardConfig().get("build.mcu"),
        "merge-bin", "-o", '"%s"' % out,
        "--flash-mode", "dio",
        "--flash-freq", "80m",
        "--flash-size", env.BoardConfig().get("upload.flash_size", "4MB"),
    ] + ['"%s"' % a for a in args])
    env.Execute(env.VerboseAction(cmd, "Erzeuge %s" % out))


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_bin)
