import textwrap

def get_doc():
    doc = """
        Command line interface for Tavros tools.

        Usage:
            tavros.py autoformat [-c | --colored]
            tavros.py collect_sources [-c | --colored]
            tavros.py cmake_gen (xcode | visual_studio | makefiles) [--tracy] [--collect_sources] [--autoformat] [-c | --colored]
            tavros.py build (sandbox) (--xcode | --visual_studio | --makefiles) [--release | --debug] [--tracy] [-c | --colored] [--verbose]
            tavros.py task create <type> <title> [-o | --open] [-c | --colored]
            tavros.py task (start | done | cancel | restart) <id> [-c | --colored]
            tavros.py task list [<filter>] [-c | --colored]
            tavros.py task open <id> [-c | --colored]
            tavros.py task <id> [-c | --colored]
            tavros.py (--show_resolved_config) [-c | --colored]
            tavros.py (-h | --help) [-c | --colored]

        Options:
            -h, --help              Show this screen
            --autoformat            Autoformat all source code files, executed before the main command
            --collect_sources       Collect source code files to the `CMakeSources.txt`, executed before the main command
            --show_resolved_config  Show resolved configuration file
            -o, --open              Open the created task file in the default program
            -c, --colored           Use colors in the output
            --tracy                 Use Tracy profiler
            --release               Build in release configuration
            --debug                 Build in debug configuration

        Commands:
            autoformat              Autoformat all source code files
            collect_sources         Collect source code files to the `CMakeSources.txt`
            cmake_gen               Generate CMake project for the given generator
            build                   Build the specified target
            task                    Task tracker, see below

        Generators:
            xcode                   Generate CMake project for Xcode
            visual_studio           Generate CMake project for Visual Studio
            makefiles               Generate CMake project for Unix Makefiles

        Targets:
            sandbox                 Build the sandbox application

        Task commands:
            task create <type> <title>   Create a task in backlog, print the path to its file (-o: also open it)
            task start <id>              backlog -> in_progress
            task done <id>               in_progress -> done
            task cancel <id>             backlog or in_progress -> done
            task restart <id>            done -> in_progress
            task list [<filter>]         Show tasks, without a filter: backlog and in_progress
            task open <id>               Open the task file in the default program
            task <id>                    Show the full status of the task and its history

        Task types:
            feature, fix, refactor, research

        Task list filters:
            backlog, in_progress, done, all

        Task ID format:
            TAV-0000, the same as TAV-0, TAV-000 or just 0
        """
    return textwrap.dedent(doc).strip()
