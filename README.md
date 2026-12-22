# Achievements Plus (Geode 6.1.0 / GD 2.2091)

Автор: **DenXaR**

Полностью обновлённое меню достижений для Geometry Dash **2.2091** на базе **Geode 6.1.0**.

## Что внутри

- **Двухпанельный дашборд** вместо одного длинного списка:
  - Слева — прокручиваемая панель из **18 категорий** (`All`, `Main Levels`, `The Tower`, `Spinoffs`, `Demons`, `Insanes`, `Online`, `Packs`, `Stars`, `Coins`, `Shards`, `Paths`, `Stats`, `Creator`, `Community`, `Secrets`, `Extras`) с иконками, счётчиком `получено / всего` и мини-прогрессбаром.
  - Справа — карточки достижений в `ScrollLayer` (обычный список или компактная сетка в 2 колонки).
- **Настоящие иконки наград** через `GJItemIcon` (куб, корабль, шар, НЛО, волна, робот, паук, свинг, джетпак, цвета, след, эффект смерти или секретная монета для `rewardID = -1`). При нажатии на иконку открывается стандартное окно `ItemInfoPopup`.
- **Живой поиск** по названию, описанию и ключу (`TextInput`).
- **Фильтры статуса**: `All` / `Done` / `Left`.
- **Прогресс-бары по статистике** для всех числовых достижений (звёзды, луны, алмазы, монеты, демоны, инсейны, прыжки, попытки, дейли, мап-паки, гаунтлеты, листы, лайки, оценки сложности, осколки, пути силы и уничтоженные игроки).
- **База всех 572 достижений 2.2091** (`resources/achievements.json`) + автоматическое подмешивание любых новых ачивок из `AchievementManager::sharedState()->m_allAchievements`.
- **Кнопка `Vanilla`** в правом верхнем углу для быстрого открытия оригинального меню игры.
- **Настройки мода** (`mod.json`): цвета игрока, компактная сетка, отображение прогресса, сначала невыполненные, подсказки к секретам (коды хранилищ), замена ванильного меню.

> Интерфейс внутри игры оставлен на английском, так как стандартные шрифты Geometry Dash (`bigFont.fnt`, `goldFont.fnt`, `chatFont.fnt`) не содержат кириллических символов.

## Как собрать `.geode`

### Вариант 1: Локально (Geode CLI + SDK 6.1.0)
Убедитесь, что установлены CMake, компилятор (MSVC на Windows / NDK на Android / Xcode на macOS), [Geode CLI](https://github.com/geode-sdk/cli) и задана переменная окружения `GEODE_SDK`, указывающая на SDK **6.1.0**.

```bash
cd achievements-plus
geode build
```

Готовый файл `denxar.achievements_plus.geode` появится в папке `build/`. Скопируйте его в `geode/mods/` и перезапустите игру.

### Вариант 2: Автоматически через GitHub Actions
В проекте уже есть готовый `.github/workflows/multi-platform.yml`:
1. Загрузите содержимое архива в новый репозиторий на GitHub.
2. Перейдите во вкладку **Actions** — сборка автоматически запустится для **Windows, macOS, iOS, Android32 и Android64**.
3. Скачайте объединённый `.geode` файл из артефакта **Build Output**.

## Структура проекта

```text
achievements-plus/
├── .github/workflows/multi-platform.yml
├── resources/achievements.json
├── src/
│   ├── main.cpp
│   ├── AchievementData.hpp / .cpp
│   ├── AchievementCard.hpp / .cpp
│   └── AchievementsPlusPopup.hpp / .cpp
├── CMakeLists.txt
├── mod.json
├── logo.png
├── about.md
├── changelog.md
└── README.md
```
