Сборка всех программ: `make`

## 1

`task1/useless` `./useless schedule.txt`

`task1/backup`  `./backup <исходный_каталог> <каталог_назначения>`

## 2

`task2/runsim` `./runsim 3` — затем вводить команды, Ctrl+D для выхода

`task2/dishes/table_file`           файл + семафоры

`task2/dishes/table_pipe`           pipe

`task2/dishes/table_messages`       очередь сообщений

`task2/dishes/table_shared_memory`  разделяемая память + семафоры

`task2/dishes/table_sockets`        sockets

Все варианты мойки запускаются одинаково (из `task2/dishes`):

```
TABLE_LIMIT=2 ./table_pipe wash_times.txt dry_times.txt dirty_dishes.txt
```
