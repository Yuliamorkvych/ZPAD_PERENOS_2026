"""Завантаження та очищення даних VHI (NOAA) для всіх областей України (код з лабораторної №2)."""
import glob
import os
import re
import urllib.request
from datetime import datetime

import numpy as np
import pandas as pd

BASE_URL = ("https://www.star.nesdis.noaa.gov/smcd/emb/vci/VH/get_TS_admin.php"
            "?country=UKR&provinceID={pid}&year1={y1}&year2={y2}&type=Mean")
DATA_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data", "vhi")
YEAR_FROM, YEAR_TO = 1982, 2024

# Індекс NOAA (англ. абетка) -> (індекс за укр. абеткою, назва)
NOAA_TO_UA = {
    1: (22, "Черкаська"), 2: (24, "Чернігівська"), 3: (23, "Чернівецька"), 4: (25, "Республіка Крим"),
    5: (3, "Дніпропетровська"), 6: (4, "Донецька"), 7: (8, "Івано-Франківська"), 8: (19, "Харківська"),
    9: (20, "Херсонська"), 10: (21, "Хмельницька"), 11: (9, "Київська"), 12: (26, "м. Київ"),
    13: (10, "Кіровоградська"), 14: (11, "Луганська"), 15: (12, "Львівська"), 16: (13, "Миколаївська"),
    17: (14, "Одеська"), 18: (15, "Полтавська"), 19: (16, "Рівненська"), 20: (27, "м. Севастополь"),
    21: (17, "Сумська"), 22: (18, "Тернопільська"), 23: (6, "Закарпатська"), 24: (1, "Вінницька"),
    25: (2, "Волинська"), 26: (7, "Запорізька"), 27: (5, "Житомирська"),
}


def download_all(data_dir=DATA_DIR):
    """Завантажує файли для областей, яких ще немає локально (без повторного довантаження)."""
    os.makedirs(data_dir, exist_ok=True)
    for pid in NOAA_TO_UA:
        if glob.glob(os.path.join(data_dir, f"vhi_id_{pid:02d}_*.csv")):
            continue
        url = BASE_URL.format(pid=pid, y1=YEAR_FROM, y2=YEAR_TO)
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=60) as resp:
            content = resp.read()
        stamp = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
        path = os.path.join(data_dir, f"vhi_id_{pid:02d}_{stamp}.csv")
        with open(path + ".part", "wb") as f:
            f.write(content)
        os.replace(path + ".part", path)


def read_file(path):
    with open(path, encoding="utf-8", errors="ignore") as f:
        raw = f.read()
    noaa_id = int(re.search(r"Province\s*[:=]\s*(\d+):", raw).group(1))
    rows = []
    for line in re.sub(r"<[^>]+>", "\n", raw).splitlines():
        parts = [p.strip() for p in line.split(",") if p.strip()]
        if len(parts) >= 7 and re.fullmatch(r"\d{4}", parts[0]):
            rows.append(parts[:7])
    df = pd.DataFrame(rows, columns=["Year", "Week", "SMN", "SMT", "VCI", "TCI", "VHI"]).apply(pd.to_numeric)
    df["noaa_id"] = noaa_id
    return df


def load_data(data_dir=DATA_DIR):
    """Повертає очищений DataFrame: province_id, province, Year, Week, VCI, TCI, VHI."""
    download_all(data_dir)
    frames = [read_file(sorted(glob.glob(os.path.join(data_dir, f"vhi_id_{pid:02d}_*.csv")))[-1])
              for pid in NOAA_TO_UA]
    df = pd.concat(frames, ignore_index=True)
    df[["VCI", "TCI", "VHI"]] = df[["VCI", "TCI", "VHI"]].replace(-1, np.nan)
    df = df.dropna(subset=["VCI", "TCI", "VHI"]).drop_duplicates(["noaa_id", "Year", "Week"])
    df["province_id"] = df["noaa_id"].map(lambda i: NOAA_TO_UA[i][0])
    df["province"] = df["noaa_id"].map(lambda i: NOAA_TO_UA[i][1])
    df[["Year", "Week"]] = df[["Year", "Week"]].astype(int)
    cols = ["province_id", "province", "Year", "Week", "VCI", "TCI", "VHI"]
    return df[cols].sort_values(["province_id", "Year", "Week"]).reset_index(drop=True)
