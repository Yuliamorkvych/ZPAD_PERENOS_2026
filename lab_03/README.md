# Лабораторна робота №3 — Візуалізація даних

## Опис завдання

Ноутбук [`lab3_visualization.ipynb`](lab3_visualization.ipynb):

* вибір багатовимірного датасету з UCI з категоріальними, цілочисельними та дійсними атрибутами і пропусками —
  [Horse Colic](https://archive.ics.uci.edu/dataset/47/horse+colic) (368 випадків коліки у коней);
* очищення даних: пропуски `?`, видалення атрибутів з > 50 % пропусків, уніфікація одиниць,
  заповнення медіаною / модою, перекодування категорій;
* графік залежності одного числового атрибута від іншого (пульс vs гематокрит);
* гістограма кількості значень у 5 діапазонах, заданих користувачем (`PULSE_BINS`);
* 8 графіків для багатовимірних даних за статтею
  [The Art of Effective Visualization of Multi-dimensional Data](https://medium.com/data-science/the-art-of-effective-visualization-of-multi-dimensional-data-6c7202990c57):
  count plot, теплова карта кореляцій, violin plot, нормовані стовпчики, 4D scatter (колір + розмір), pair plot.

## Вимоги до системи

* Python **3.10+** (перевірено на 3.13)
* pip
* доступ до інтернету (датасет завантажується автоматично, ~15 КБ)

## Налаштування середовища

```bash
cd lab_03
python -m venv venv
source venv/bin/activate          # Windows: venv\Scripts\activate
pip install -r requirements.txt
```

## Отримання даних

Перша кодова комірка сама завантажує архів з UCI у теку `data/` (лише якщо файлів ще немає).
Вручну: завантажити https://archive.ics.uci.edu/static/public/47/horse+colic.zip і розпакувати в `lab_03/data/`.

## Запуск

```bash
jupyter notebook lab3_visualization.ipynb
```

або без інтерфейсу:

```bash
jupyter nbconvert --to notebook --execute --inplace lab3_visualization.ipynb
```
