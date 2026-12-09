"""Лабораторна робота №5. Веб-застосунок Streamlit для аналізу індексів VCI / TCI / VHI."""
import pandas as pd
import plotly.express as px
import streamlit as st

from vhi_data import load_data

st.set_page_config(page_title="VHI України — Лабораторна №5", layout="wide")


@st.cache_data(show_spinner="Завантаження даних NOAA…")
def get_data():
    return load_data()


df = get_data()
REGIONS = df.drop_duplicates("province_id").sort_values("province_id")["province"].tolist()
YEAR_MIN, YEAR_MAX = int(df["Year"].min()), int(df["Year"].max())

DEFAULTS = {
    "index": "VHI",
    "region": REGIONS[0],
    "weeks": (1, 52),
    "years": (YEAR_MIN, YEAR_MAX),
    "sort_asc": False,
    "sort_desc": False,
}
for key, value in DEFAULTS.items():
    st.session_state.setdefault(key, value)


def reset_filters():
    for key, value in DEFAULTS.items():
        st.session_state[key] = value


st.title("Індекси стану рослинності України (NOAA)")
controls, content = st.columns([1, 3], gap="large")

# ------------------------------------------------------------------ колонка з елементами керування
with controls:
    st.subheader("Фільтри")
    index = st.selectbox("Індекс", ["VCI", "TCI", "VHI"], key="index")
    region = st.selectbox("Область", REGIONS, key="region")
    weeks = st.slider("Тижні", 1, 52, key="weeks")
    years = st.slider("Роки", YEAR_MIN, YEAR_MAX, key="years")
    sort_asc = st.checkbox("Сортувати за зростанням", key="sort_asc")
    sort_desc = st.checkbox("Сортувати за спаданням", key="sort_desc")
    st.button("Скинути фільтри", on_click=reset_filters, type="primary", use_container_width=True)

    if sort_asc and sort_desc:
        st.warning("Обрано обидва типи сортування — вони взаємовиключні, тому дані показано "
                   "без сортування (у хронологічному порядку).")

# ------------------------------------------------------------------ фільтрація
in_period = df["Year"].between(*years) & df["Week"].between(*weeks)
period = df[in_period]
selected = period[period["province"] == region][["Year", "Week", index]].copy()

if sort_asc and not sort_desc:
    selected = selected.sort_values(index, ascending=True)
elif sort_desc and not sort_asc:
    selected = selected.sort_values(index, ascending=False)

# ------------------------------------------------------------------ колонка з результатами
with content:
    st.caption(f"**{index}**, {region} область · роки {years[0]}–{years[1]} · тижні {weeks[0]}–{weeks[1]} · "
               f"записів: {len(selected)}")
    tab_table, tab_series, tab_compare = st.tabs(["Таблиця", "Часовий ряд", "Порівняння з областями"])

    with tab_table:
        st.dataframe(selected.reset_index(drop=True), use_container_width=True, height=520)
        if not selected.empty:
            c1, c2, c3, c4 = st.columns(4)
            c1.metric("Мінімум", f"{selected[index].min():.2f}")
            c2.metric("Максимум", f"{selected[index].max():.2f}")
            c3.metric("Середнє", f"{selected[index].mean():.2f}")
            c4.metric("Медіана", f"{selected[index].median():.2f}")

    with tab_series:
        series = selected.sort_values(["Year", "Week"]).copy()
        series["Дата"] = pd.to_datetime(series["Year"].astype(str) + "-1", format="%Y-%j") + \
            pd.to_timedelta((series["Week"] - 1) * 7, unit="D")
        fig = px.line(series, x="Дата", y=index, markers=len(series) < 200,
                      title=f"{index} — {region} область")
        st.plotly_chart(fig, use_container_width=True)

    with tab_compare:
        means = period.groupby("province")[index].mean().sort_values()
        colors = ["Обрана область" if p == region else "Інші області" for p in means.index]
        fig = px.bar(x=means.values, y=means.index, orientation="h", color=colors,
                     color_discrete_map={"Обрана область": "crimson", "Інші області": "lightsteelblue"},
                     labels={"x": f"Середній {index}", "y": "", "color": ""},
                     title=f"Середній {index} за обраний період: {region} vs інші області", height=700)
        fig.update_yaxes(categoryorder="total ascending")
        fig.add_vline(x=means.mean(), line_dash="dash", annotation_text="середнє по Україні")
        st.plotly_chart(fig, use_container_width=True)

        rank = list(means.sort_values(ascending=False).index).index(region) + 1
        st.info(f"{region} область посідає **{rank} місце з {len(means)}** за середнім {index} "
                f"у вибраному періоді.")
