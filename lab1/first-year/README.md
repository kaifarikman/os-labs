# Происхождение исходников

Копии `lab_2` и `lab_5` получены из `fundamental-computer-science-labs`, второй семестр, коммит `c5cae80ff1c1a82f03149f7a2bee924c33cc951a` командой `git archive` из отслеживаемых каталогов `src`, `include`, `data` и Makefile второй лабораторной. Исходный репозиторий не изменён. В локальной копии из `src/sort.c` удалён комментарий. В `lab_5/src/io.c` проверяются ошибки записи и окончательного сброса буфера при закрытии файла. В `lab_5/src/app.c` ошибка сохранения графа или результата приводит к коду завершения 2. Сценарий проверяет оба пути записи с помощью `/dev/full`. Исполняемые файлы создаются сценарием `../run-first-year.sh` внутри Ubuntu.

Запуск из корня репозитория:

```sh
docker run --rm -it --cap-add SYS_PTRACE --security-opt seccomp=unconfined -v "$PWD:/work" -w /work/lab1 ubuntu:24.04 bash
apt-get update && apt-get install -y build-essential strace
./run-first-year.sh
```

Команды компиляции и сценарии находятся в `run-first-year.sh`; результаты перезаписываются в `results/first-year`. Сортировка и поиск используют вход `lab_2/data/input.txt` и запросы 7 и 999. Граф и порядок сохраняются в результаты; отсутствующие файлы намеренно не существуют.
