import os
import re
import subprocess
from dataclasses import dataclass
from pathlib import Path
from .utils import get_platform_name
from . import task_history
from .log import (log_print, CL_RESET, CL_BRIGHT, CL_COMMAND, CL_ERROR,
                  CL_YELLOW, CL_GREEN, CL_BLUE, CL_MAGENTA, CL_GRAY)

ID_PREFIX = 'TAV-'
STATUSES = ('backlog', 'in_progress', 'done')
TYPES = ('feature', 'fix', 'refactor', 'research')

# command -> (statuses it can be applied from, target status, note for the output)
TRANSITIONS = {
    'start':   (('backlog',), 'in_progress', ''),
    'done':    (('in_progress',), 'done', ''),
    'cancel':  (('backlog', 'in_progress'), 'done', 'cancelled'),
    'restart': (('done',), 'in_progress', 'restarted'),
}

COMMAND_WORDS = ('create', 'list', 'open') + tuple(TRANSITIONS)
LIST_FILTERS = STATUSES + ('all',)

# Colors of the output, all in one place
COLOR_STATUS = {
    'backlog':     CL_BLUE + CL_BRIGHT,
    'in_progress': CL_YELLOW + CL_BRIGHT,
    'done':        CL_GREEN + CL_BRIGHT,
}
COLOR_ID = CL_COMMAND       # task IDs, file paths
COLOR_TYPE = CL_MAGENTA     # [feature], [fix], ...
COLOR_LABEL = CL_GRAY       # counters, labels, hints, notes
COLOR_ERROR = CL_ERROR      # the title of a task has no color: it is the default one

# File name of a task: strictly `TAV-0001`
_ID_RE = re.compile(rf'^{re.escape(ID_PREFIX)}(\d{{4,}})$')
# Task ID typed by the user: `TAV-0001`, `TAV-1`, `tav-001`, `1`, `0001`
_USER_ID_RE = re.compile(rf'^(?:{re.escape(ID_PREFIX)})?(\d+)$', re.IGNORECASE)
_TITLE_RE = re.compile(r'^#\s*\[([a-z]+)\]\s*(.*?)\s*$')
_TYPE_COLUMN_WIDTH = max(len(f'[{t}]') for t in TYPES) + 2


class TaskError(Exception):
    """A user-facing error: wrong ID, wrong transition, etc."""


@dataclass
class Task:
    id: str
    status: str
    path: Path

    @property
    def number(self) -> int:
        return int(_ID_RE.match(self.id).group(1))

def _colored(color: str, text: str) -> str:
    return f'{color}{text}{CL_RESET}'


# How the events of the history are shown
_EVENT_PAST = {'create': 'created', 'start': 'started', 'done': 'done',
               'cancel': 'cancelled', 'restart': 'restarted'}
_EVENT_WIDTH = max(len(name) for name in _EVENT_PAST.values())


def _warn(text: str) -> None:
    log_print(f'{_colored(CL_YELLOW, "warning:")} {text}')


def _record(root: Path, task_id: str, event: str, from_status: str, to_status: str) -> None:
    """Writes the event to the history. A failure is only a warning: the task is already changed."""
    try:
        task_history.append(root, task_id, event, from_status, to_status)
    except (OSError, ValueError) as e:
        _warn(f'cannot write history: {e}')


def _format_history(root: Path, task_id: str) -> list[str]:
    events, warnings = task_history.read(root, task_id)
    label = _colored(COLOR_LABEL, 'history:')
    if not events:
        lines = [f'{label} (none)']
    else:
        lines = [label]
        for ev in events:
            past = _EVENT_PAST[ev.event]
            line = f'  {_colored(COLOR_LABEL, ev.date)}  '
            if ev.event == 'create':
                line += _colored(COLOR_STATUS[ev.to_status], past)
            else:
                line += _colored(COLOR_STATUS[ev.to_status], past.ljust(_EVENT_WIDTH))
                line += '  ' + _colored(COLOR_LABEL, f'{ev.from_status} -> {ev.to_status}')
            lines.append(line)
    lines += [f'{_colored(CL_YELLOW, "warning:")} {w}' for w in warnings]
    return lines


def _format_id(number: int) -> str:
    return f'{ID_PREFIX}{number:04d}'


def parse_id(text: str) -> int | None:
    """
    Number of a task from any accepted spelling, or None if the text is not an ID.
    `TAV-0001`, `TAV-001`, `TAV-1`, `tav-1`, `0001` and `1` all give 1.
    """
    match = _USER_ID_RE.match(text.strip())
    return int(match.group(1)) if match else None


def same_id(a: str, b: str) -> bool:
    """Compares two task IDs by number: `TAV-1 == TAV-0001 == 1`."""
    number_a, number_b = parse_id(a), parse_id(b)
    return number_a is not None and number_a == number_b


def normalize_id(text: str) -> str:
    """Canonical ID (`TAV-0001`) from any accepted spelling."""
    number = parse_id(text)
    if number is None:
        raise TaskError(f"invalid ID '{text}' (expected {ID_PREFIX}0000 or just a number)")
    return _format_id(number)


def _display_path(path: Path) -> str:
    try:
        return path.relative_to(Path.cwd()).as_posix()
    except ValueError:
        return path.as_posix()


def _scan(root: Path, status: str) -> list[Task]:
    """All tasks in one status folder, sorted by ID."""
    folder = root / status
    if not folder.is_dir():
        return []
    tasks = [Task(p.stem, status, p) for p in folder.glob('*.md') if _ID_RE.match(p.stem)]
    tasks.sort(key=lambda t: t.number)
    return tasks


def _find(root: Path, task_id: str) -> Task:
    task_id = normalize_id(task_id)
    found = [t for status in STATUSES for t in _scan(root, status) if t.id == task_id]
    if not found:
        raise TaskError(f'{task_id} not found')
    if len(found) > 1:
        places = ', '.join(t.status for t in found)
        raise TaskError(f'{task_id} exists in several folders ({places})')
    return found[0]


def _next_number(root: Path) -> int:
    """Next free number. Looks at all folders, numbers are never reused."""
    numbers = [t.number for status in STATUSES for t in _scan(root, status)]
    return max(numbers, default=0) + 1


def _read_header(path: Path) -> tuple[str, str]:
    """Returns (type, title). Falls back to ('?', first line) for a broken header."""
    text = path.read_text(encoding='utf-8')
    first_line = text.splitlines()[0] if text.strip() else ''
    match = _TITLE_RE.match(first_line)
    if match and match.group(1) in TYPES:
        return match.group(1), match.group(2)
    return '?', first_line



def open_task_file(path: Path) -> None:
    """Opens the file in the program the system associates with it. Does not wait for it."""
    platform_name = get_platform_name()
    try:
        if platform_name == 'windows':
            os.startfile(path)
        elif platform_name == 'macos':
            subprocess.Popen(['open', str(path)])
        else:
            subprocess.Popen(['xdg-open', str(path)],
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    except OSError as e:
        raise TaskError(f'cannot open {_display_path(path)}: {e}')


def open_task(root: Path, task_id: str) -> Path:
    task = _find(root, task_id)
    open_task_file(task.path)
    return task.path


def create_task(root: Path, task_type: str, title: str) -> Path:
    if task_type not in TYPES:
        raise TaskError(f"unknown type '{task_type}' (allowed: {', '.join(TYPES)})")
    title = ' '.join(title.split())
    if not title:
        raise TaskError('title is empty')

    folder = root / 'backlog'
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f'{_format_id(_next_number(root))}.md'

    # 'x' - never overwrite an existing file
    with open(path, 'x', encoding='utf-8', newline='\n') as f:
        f.write(f"""# [{task_type}] {title}

## Description

A short description of the task and its goal.

## Tasks

- [ ] Implement ...
- [ ] Add ...
- [ ] Verify ...

## Notes

Thoughts, comments, technical notes, ideas.
""")

    _record(root, path.stem, 'create', task_history.NO_STATUS, 'backlog')
    return path


def move_task(root: Path, command: str, task_id: str) -> str:
    """The only place where a task changes its status."""
    from_statuses, to_status, note = TRANSITIONS[command]
    task = _find(root, task_id)

    if task.status not in from_statuses:
        expected = ' or '.join(from_statuses)
        available = ' or '.join(
            f'task {name}' for name, (allowed, _, _) in TRANSITIONS.items() if task.status in allowed)
        raise TaskError(f'{task.id} is in {task.status}, expected {expected} (use: {available})')

    target_folder = root / to_status
    target_folder.mkdir(parents=True, exist_ok=True)
    target = target_folder / task.path.name
    if target.exists():
        raise TaskError(f'{_display_path(target)} already exists')

    task.path.rename(target)
    _record(root, task.id, command, task.status, to_status)

    result = (f'{_colored(COLOR_ID, task.id)}: {_colored(COLOR_STATUS[task.status], task.status)}'
              f' -> {_colored(COLOR_STATUS[to_status], to_status)}')
    if note:
        result += f' {_colored(COLOR_LABEL, f"({note})")}'
    return result


def _format_group(root: Path, status: str) -> str:
    tasks = _scan(root, status)
    lines = [_colored(COLOR_STATUS[status], status) + _colored(COLOR_LABEL, f' ({len(tasks)}):')]
    if not tasks:
        lines.append('  (empty)')
    for task in tasks:
        task_type, title = _read_header(task.path)
        type_text = f'[{task_type}]'
        # pad by the plain text, colors do not take space
        padding = ' ' * (_TYPE_COLUMN_WIDTH - len(type_text))
        lines.append(f'  {_colored(COLOR_ID, task.id)}  {_colored(COLOR_TYPE, type_text)}{padding}{title}')
    return '\n'.join(lines)


def list_tasks(root: Path, list_filter: str | None) -> str:
    if list_filter is None:
        # backlog first, current tasks at the bottom, done is hidden
        groups = [_format_group(root, 'backlog'), _format_group(root, 'in_progress')]
        done_count = len(_scan(root, 'done'))
        hint = _colored(COLOR_STATUS['done'], 'done') + _colored(COLOR_LABEL, f': {done_count} (task list done)')
        return '\n\n'.join(groups) + f'\n\n{hint}'

    if list_filter not in LIST_FILTERS:
        raise TaskError(f"unknown filter '{list_filter}' (allowed: {', '.join(LIST_FILTERS)})")

    statuses = STATUSES if list_filter == 'all' else (list_filter,)
    return '\n\n'.join(_format_group(root, s) for s in statuses)


def show_task(root: Path, task_id: str) -> str:
    task = _find(root, task_id)
    content = task.path.read_text(encoding='utf-8').rstrip('\n')
    header = [f'{_colored(COLOR_LABEL, "status:")} {_colored(COLOR_STATUS[task.status], task.status)}',
              f'{_colored(COLOR_LABEL, "file:")}   {_colored(COLOR_ID, _display_path(task.path))}',
              *_format_history(root, task.id)]
    return '\n'.join(header) + f'\n\n{content}'


def run_task_command(cfg, args) -> int:
    """Runs `tavros.py task ...`. Prints the result, returns the exit code."""
    try:
        try:
            root = Path(str(cfg.path.tasks))
        except (AttributeError, KeyError):
            raise TaskError('`path.tasks` is not set in the config')

        if args['create']:
            path = create_task(root, args['<type>'], args['<title>'])
            log_print(_colored(COLOR_ID, _display_path(path)))
            if args['--open']:
                open_task_file(path)
            return 0

        if args['open']:
            log_print(_colored(COLOR_ID, _display_path(open_task(root, args['<id>']))))
            return 0

        if args['list']:
            log_print(list_tasks(root, args['<filter>']))
            return 0

        for command in TRANSITIONS:
            if args[command]:
                log_print(move_task(root, command, args['<id>']))
                return 0

        # `task <id>`
        task_id = args['<id>']
        if task_id in COMMAND_WORDS:
            raise TaskError(f"missing arguments for '{task_id}'")
        log_print(show_task(root, task_id))
        return 0

    except TaskError as e:
        log_print(f'{COLOR_ERROR}error:{CL_RESET} {e}')
        return 1
