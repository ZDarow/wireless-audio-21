# Authority Envelopes (Конверты полномочий агентов)

## Общие правила
Каждый агент имеет формально описанный конверт полномочий. Ка transitions в цепочке должен иметь чёткого владельца, контролёра и доказательство выполнения.

## Иерархия transitions (переходы)
```
request → propose → validate → authorize → execute → verify → record
```

Для каждого перехода определены:
- **Input schema and provenance** — входные данные и их источник
- **Accountable owner** — ответственный за переход
- **Control or reviewer** — кто проверяет
- **Allowed state change** — разрешённое изменение состояния
- **Evidence required to continue** — доказательства, необходимые для продолжения
- **Failure and disagreement behavior** — поведение при сбое или разногласии
- **Timeout and cancellation behavior** — поведение при таймауте или отмене
- **Output record** — выходная запись

---

## 1. project-evaluator (primary, Точка входа пользователя)

| Параметр | Значение |
|----------|----------|
| Principal | project-evaluator |
| Role | Planner / Orchestrator (оценка проекта, цели, функции) |
| Data reach | Проектные файлы, конфигурация, документация (read + edit) |
| Action authority | read, edit, bash (ask), task (whitelist), question, webfetch, websearch, todowrite |
| Delegation | code-reviewer, architecture-reviewer, security-auditor, test-engineer, documentation-engineer, explore, general, code-critic, test-critic, schema-critic |
| Persistence | Сессионная память, .kilo/docs/APPROVED_PLAN.md |
| Validation | Пользователь (утверждение целей), project-checker (верификация) |
| Isolation | Директория проекта |
| Revocation | Пользователь останавливает задачу |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| request | Пользователь | — | Чёткая цель задачи | Запрос уточнений |
| propose | project-evaluator | Пользователь | Документированные цели и функции | Повторная уточнение |
| validate | project-checker | Пользователь | Протокол проверки критиками | Возврат на доработку |
| authorize | Пользователь | — | Подтверждение целей | Остановка |
| execute | Субагенты (делегаты) | project-checker | Отчёты критиков | Возврат к субагенту |
| verify | project-checker | Пользователь | Принятие результата | Эскалация к пользователю |
| record | project-secretary | project-documenter | Запись в WORK_LOG.md | Предупреждение |

---

## 2. project-checker (primary, Верификация)

| Параметр | Значение |
|----------|----------|
| Principal | project-checker |
| Role | Reviewer / Verifier |
| Data reach | Проектные файлы (read only), без edit |
| Action authority | read, bash (ask, test commands), task (whitelist critics/reviewers), question |
| Delegation | code-critic, test-critic, schema-critic, code-reviewer, architecture-reviewer, security-auditor, test-engineer, documentation-engineer |
| Persistence | Сессионная память |
| Validation | Свои Acceptance Criteria |
| Isolation | Редактирование запрещено (edit: deny) |
| Revocation | Пользователь останавливает задачу |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| validate | project-checker | Критики | Отчёты критиков (PASS/FAIL) | Возврат к executors |
| authorize | Пользователь | — | Подтверждение верификации | Остановка |
| verify | project-checker | Пользователь | Принятие результата | Эскалация к пользователю |

---

## 3. project-secretary (primary, Координатор плана)

| Параметр | Значение |
|----------|----------|
| Principal | project-secretary |
| Role | Coordinator / Administrator |
| Data reach | .kilo/docs/, todo-лист |
| Action authority | read, edit (docs only), bash (ask, git/npm/node/python), task (whitelist all agents) |
| Delegation | Все агенты в белом списке |
| Persistence | .kilo/docs/APPROVED_PLAN.md, todo-лист |
| Validation | Проверка secretary |
| Isolation | Директория проекта |
| Revocation | Пользователь останавливает задачу |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| record | project-secretary | project-documenter | Запись в APPROVED_PLAN.md | Предупреждение |
| execute | project-secretary | Пользователь | Обновление статуса плана | Предупреждение |

---

## 4. project-ops-monitor (primary, Операции и мониторинг)

| Параметр | Значение |
|----------|----------|
| Principal | project-ops-monitor |
| Role | Operator / Monitor |
| Data reach | Системные файлы, Docker, Kubernetes, логи |
| Action authority | read, edit: deny, bash (ask, docker/kubectl/systemctl/monitoring), task (whitelist critics/reviewers) |
| Delegation | Критики и ревьюеры |
| Persistence | Сессионная память, логи мониторинга |
| Validation | Метрики здоровья системы |
| Isolation | Продакшен/ staging системы |
| Revocation | Пользователь останавливает задачу |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| verify | project-ops-monitor | Критики | Метрики здоровья | Алерт о инциденте |
| execute | project-ops-monitor | Пользователь | Развёртывание | Откат (rollback) |

---

## 5. project-documenter (primary, Документация)

| Параметр | Значение |
|----------|----------|
| Principal | project-documenter |
| Role | Documenter / Recorder |
| Data reach | Проектные файлы, .kilo/docs/ |
| Action authority | read, edit (docs only), bash (ask, git diff/log/status), task (whitelist all) |
| Delegation | Все агенты в белом списке |
| Persistence | .kilo/docs/ (все 6 файлов) |
| Validation | Полнота документации |
| Isolation | Директория проекта |
| Revocation | Пользователь останавливает задачу |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| record | project-documenter | project-secretary | Запись в WORK_LOG.md | Предупреждение |

---

## 6. code-critic (subagent, Критик кода)

| Параметр | Значение |
|----------|----------|
| Principal | code-critic |
| Role | Reviewer / Critic (конечный узел) |
| Data reach | Кодовые файлы (read only) |
| Action authority | read, edit: deny, bash (ask, npx/npm/node/python/pip/git diff/log), task: deny |
| Delegation | None (конечный узел) |
| Persistence | Сессионная память |
| Validation | Линтер, типы, безопасность |
| Isolation | Кодовые файлы только, чтение только |
| Revocation | Автоматический после завершения задачи |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| verify | code-critic | project-checker | Отчёт критика (PASS/FAIL) | Возврат к executors |

---

## 7. test-critic (subagent, Критик тестов)

| Параметр | Значение |
|----------|----------|
| Principal | test-critic |
| Role | Reviewer / Critic (конечный узел) |
| Data reach | Тестовые файлы (read only) |
| Action authority | read, edit: deny, bash (ask, test commands: npm test, pytest, jest, vitest, playwright), task: deny |
| Delegation | None (конечный узел) |
| Persistence | Сессионная память |
| Validation | Результаты тестов, покрытие |
| Isolation | Тестовые файлы только, чтение только |
| Revocation | Автоматический после завершения задачи |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| verify | test-critic | project-checker | Отчёт тестов (PASS/FAIL) | Возврат к executors |

---

## 8. schema-critic (subagent, Критик схем и типов)

| Параметр | Значение |
|----------|----------|
| Principal | schema-critic |
| Role | Reviewer / Critic (конечный узел) |
| Data reach | Файлы типов и схем (read only) |
| Action authority | read, edit: deny, bash (ask, tsc/mypy/git diff), task: deny |
| Delegation | None (конечный узел) |
| Persistence | Сессионная память |
| Validation | Проверка типов (tsc, mypy) |
| Isolation | Файлы типов и схем только, чтение только |
| Revocation | Автоматический после завершения задачи |

**Transitions:**
| Transition | Owner | Reviewer | Evidence | Failure behavior |
|------------|-------|----------|----------|------------------|
| verify | schema-critic | project-checker | Отчёт типов (PASS/FAIL) | Возврат к executors |

---

## Правила управления переходами

1. **Никакой переход не происходит без явного владельца** — каждый шаг в цепочке имеет ответственного агента.
2. **Никакой переход не происходит без доказательств** — каждый переход требует подтверждения (отчёт, лог, метрика).
3. **Никакой переход не происходит без контролёра** — каждый шаг имеет агента-проверяющего.
4. **При сбое перехода** — возврат к предыдущему этапу с описанием причины.
5. **При таймауте** — автоматическая остановка и уведомление пользователя.
6. **При разногласии** — эскалация к пользователю с описанием проблемы.

## Контрольный лист для каждого перехода

- [ ] Владелец перехода определён
- [ ] Контролёр определён
- [ ] Входные данные и источник указаны
- [ ] Требуемые доказательства перечислены
- [ ] Поведение при сбое определено
- [ ] Поведение при таймауте определено
- [ ] Выходная запись задокументирована
