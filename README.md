# ProjectDB — База данных проектов

Многоуровневая иерархическая база данных проектов на **Qt 6.8 / QML 6.8 / PostgreSQL**.

---

## Требования

- **Qt 6.8+** с модулями: `Core`, `Quick`, `Qml`, `Sql`
- **PostgreSQL 13+**
- **Драйвер QPSQL** (`libqt6sql-psql` / `qt6-qtbase-postgresql`)
- **CMake 3.21+**, компилятор с поддержкой C++17

---

## Настройка PostgreSQL

```sql
-- Создание базы данных и пользователя
CREATE DATABASE projects;
CREATE USER projects_user WITH PASSWORD 'secret';
GRANT ALL PRIVILEGES ON DATABASE projects TO projects_user;
```
Параметры подключения по умолчанию:
```
| Поле | Значение |
|------|---------|
| Host | localhost |
| Port | 5432 |
| DB   | postgres |
| User | postgres |
```
---

## Схема таблицы (создаётся автоматически)

```sql
CREATE TABLE IF NOT EXISTS projects (
    id          SERIAL PRIMARY KEY,
    designation TEXT        NOT NULL UNIQUE,   -- уникальное обозначение
    start_date  TIMESTAMPTZ NOT NULL,
    end_date    TIMESTAMPTZ NOT NULL,
    comment     TEXT        DEFAULT '',
    parent_id   INT         REFERENCES projects(id) ON DELETE CASCADE,
    depth       INT         NOT NULL DEFAULT 0, -- 0..4 (макс. 5 уровней)
    CHECK (end_date > start_date)
);
```

---

## Импорт данных из JSON

Формат файла json

```json
[
  {
    "designation": "PROJECT-A",
    "start_date":  "2025-01-01T00:00:00",
    "end_date":    "2025-12-31T23:59:59",
    "comment":     "Корневой проект"
  },
  {
    "designation": "PROJECT-A.Sub1",
    "start_date":  "2025-02-01T00:00:00",
    "end_date":    "2025-06-30T23:59:59",
    "parent":      "PROJECT-A",
    "comment":     "Под-проект"
  }
]
```

