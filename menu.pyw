#!/usr/bin/env python3
"""Game menu for Windows: pick a game by its marquee and preview, Enter starts it in MAME."""
import os
import subprocess
import tkinter as tk
from pathlib import Path
from tkinter import messagebox

from PIL import Image, ImageTk

HERE = Path(__file__).resolve().parent
ART = HERE / "frontend" / "artwork"
LOCAL_MAME = HERE / "mame" / "mame0289b_x64"  # installed by setup-mame.ps1
if not (LOCAL_MAME / "mame.exe").exists():
    LOCAL_MAME = Path.home() / "Documents" / "Mostro" / "mame0289b_x64"
MAME_DIR = Path(os.environ.get("MAMEDIR", LOCAL_MAME))

# title, folder, ROM name, MAME system, short description
GAMES = [
    ("Tin Sparrows", "tin-sparrows", "tinsparrows", "genesis",
     "Squadra vista dall'alto. Frecce, Ctrl fuoco, Alt granata, 1 start."),
    ("Dune Spikers", "dune-spikers", "dunespikers", "genesis",
     "Beach volley 2 contro 2. Frecce, Ctrl colpo, Alt salto, Spazio di là, 1 start."),
    ("Noggin Volley", "noggin-volley", "nogginvolley", "genesis",
     "Volley 1 contro 1. Frecce, Alt o su per saltare, 1 start."),
    ("Rooftop Rivals", "rooftop-rivals", "rooftoprivals", "genesis",
     "Lanci tra i tetti. Su/giù angolo, destra/sinistra potenza, Ctrl lancia, 1 start."),
    ("Midnight Moggy", "midnight-moggy", "midnightmoggy", "genesis",
     "La gatta nel vicolo. Frecce, Ctrl o su salto, giù+Ctrl scendi, 1 start."),
    ("Sigil Spire", "sigil-spire", "sigilspire", "genesis",
     "Mondi sospesi, 50 stanze collegate. Frecce, Ctrl salto, Alt congela, Spazio piuma, 1 start."),
    ("Scarlet Scarf", "scarlet-scarf", "scarletscarf", "genesis",
     "PROTOTIPO platform. Frecce: tocco = passo, tenute = corsa. Alt cauto, Ctrl salto, su/giu sali e scendi, 1 start."),
    ("Sunday Sevens", "sunday-sevens", "sundaysevens", "genesis",
     "PROTOTIPO calcio a 7. Frecce, Ctrl passa / tieni per tirare o scivolata, Alt palla alta, 1 start."),
]

BACK, FRONT, MARK = "#101018", "#e8e8f0", "#ffd028"
WIDTH, MARQUEE_H, PREVIEW_H = 640, 180, 448


class Menu:
    def __init__(self, root):
        self.root = root
        self.process = None
        root.title("I nostri giochi")
        root.configure(bg=BACK)
        root.resizable(False, False)

        self.list = tk.Listbox(root, width=18, height=len(GAMES), font=("Segoe UI", 18, "bold"),
                               bg=BACK, fg=FRONT, selectbackground=MARK, selectforeground=BACK,
                               activestyle="none", highlightthickness=0, borderwidth=0,
                               exportselection=False)
        for game in GAMES:
            self.list.insert(tk.END, " " + game[0])
        self.list.grid(row=0, column=0, rowspan=3, sticky="n", padx=12, pady=12)

        self.marquee = tk.Label(root, bg=BACK, borderwidth=0)
        self.marquee.grid(row=0, column=1, padx=(0, 12), pady=(12, 6))
        self.preview = tk.Label(root, bg=BACK, borderwidth=0)
        self.preview.grid(row=1, column=1, padx=(0, 12))
        self.info = tk.Label(root, bg=BACK, fg=FRONT, font=("Segoe UI", 11), wraplength=WIDTH)
        self.info.grid(row=2, column=1, pady=(6, 12))

        self.images = []
        for _, _, rom, _, _ in GAMES:
            self.images.append((self.load("marquee", rom, (WIDTH, MARQUEE_H)),
                                self.load("snap", rom, (WIDTH, PREVIEW_H))))

        self.list.bind("<<ListboxSelect>>", lambda event: self.show())
        self.list.bind("<Double-Button-1>", lambda event: self.play())
        root.bind("<Return>", lambda event: self.play())
        root.bind("<Escape>", lambda event: root.destroy())
        for widget in (self.marquee, self.preview):
            widget.bind("<Button-1>", lambda event: self.play())
        self.list.selection_set(0)
        self.list.activate(0)
        self.list.focus_set()
        self.show()

    def load(self, kind, rom, size):
        path = ART / kind / f"{rom}.png"
        image = Image.open(path).convert("RGB") if path.exists() else Image.new("RGB", size, BACK)
        return ImageTk.PhotoImage(image.resize(size, Image.NEAREST))

    def selected(self):
        picked = self.list.curselection()
        return picked[0] if picked else 0

    def show(self):
        index = self.selected()
        marquee, preview = self.images[index]
        self.marquee.configure(image=marquee)
        self.preview.configure(image=preview)
        self.info.configure(text=GAMES[index][4] + "\nInvio o doppio clic per giocare, Esc per uscire.")

    def play(self):
        if self.process and self.process.poll() is None:
            return  # a game is already running
        _, folder, rom, system, _ = GAMES[self.selected()]
        mame = MAME_DIR / "mame.exe"
        cart = HERE / "games" / folder / "release" / f"{rom}.bin"
        for path in (mame, cart):
            if not path.exists():
                messagebox.showerror("I nostri giochi", f"File non trovato:\n{path}")
                return
        self.process = subprocess.Popen(
            [str(mame), system, "-cart", str(cart), "-skip_gameinfo", "-window"], cwd=MAME_DIR)


if __name__ == "__main__":
    window = tk.Tk()
    Menu(window)
    window.mainloop()
