# Лабораторна робота №2 — Наука про дані: підготовчий етап

## Опис завдання

**Частина 1 — [`part1_vhi.ipynb`](part1_vhi.ipynb)**

* створення віртуального середовища `venv`;
* завантаження (`urllib`) даних VHI-індексу NOAA для всіх 27 адміністративних одиниць України
  (з датою та часом у назві файлу, захистом від повторного довантаження та колізій);
* зчитування у `pandas.DataFrame` та очищення даних (зайві стовпці, HTML-теги, пропуски `-1`);
* заміна індексів областей з англійської абетки на українську (1 — Вінницька);
* вибірки: ряд VHI за рік, за діапазон років для кількох областей, min / max / mean / median, додаткові вибірки.

**Частина 2 — [`part2_power.ipynb`](part2_power.ipynb)**

* завантаження датасету [Individual Household Electric Power Consumption](https://archive.ics.uci.edu/dataset/235/individual+household+electric+power+consumption);
* data cleaning;
* вибірки (потужність > 5 кВт; струм 19–20 А; 500 000 випадкових записів; вечірнє споживання > 6 кВт);
* профілювання часу виконання модулем `timeit`;
* нормування та стандартизація, коефіцієнти Пірсона та Спірмена, One Hot Encoding.

## Вимоги до системи

* Python **3.10+** (перевірено на 3.11–3.13)
* pip
* ~1 ГБ вільної оперативної пам'яті (датасет частини 2 — ≈2 млн рядків)
* доступ до інтернету для завантаження даних

## Налаштування середовища

```bash
cd lab_02

# 1. Створити та активувати віртуальне середовище
python -m venv venv
source venv/bin/activate          # Linux / macOS
# venv\Scripts\activate           # Windows

# 2. Встановити залежності
pip install -r requirements.txt

# 3. (необов'язково) Зареєструвати ядро для Jupyter
python -m ipykernel install --user --name lab02-venv --display-name "Python (lab02-venv)"
```

## Отримання даних

* **Частина 1:** дані завантажуються автоматично першою кодовою коміркою (`download_all()`) у теку `data/vhi/`.
  Повторний запуск не перезавантажує наявні файли; для оновлення — `download_all(force=True)`.
* **Частина 2:** датасет завантажується автоматично (`get_dataset()`) у теку `data/`.
  Якщо автоматичне завантаження не вдалося — завантажте архів вручну з
  [UCI](https://archive.ics.uci.edu/dataset/235/individual+household+electric+power+consumption)
  і покладіть файл `household_power_consumption.txt` у `lab_02/data/`.

Тека `data/` додана в `.gitignore` і в репозиторій не потрапляє.

## Запуск

```bash
jupyter notebook
```

Відкрити `part1_vhi.ipynb` / `part2_power.ipynb` і виконати **Kernel → Restart & Run All**.

Або без інтерфейсу:

```bash
jupyter nbconvert --to notebook --execute --inplace part1_vhi.ipynb
jupyter nbconvert --to notebook --execute --inplace part2_power.ipynb
```
