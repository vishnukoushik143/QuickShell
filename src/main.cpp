#include <iostream>
#include <string>
#include <vector>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <readline/readline.h>

#include "bin/exit.hpp"
#include "bin/echo.hpp"
#include "bin/type.hpp"
#include "bin/pwd.hpp"
#include "bin/cd.hpp"

#include "bin/helper/find_executable.hpp"
#include "bin/helper/command_parser.hpp"
#include "bin/helper/command_executer.hpp"
#include "bin/helper/HistoryManager.hpp"

#include "bin/models/Command.hpp"

#include "bin/builtins.hpp"

namespace fs = std::filesystem;

int main()
{
    // Flush after every std::cout / std:cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    init_builtins();

    HistoryManager::init_history();
    HistoryManager::load_history();

    char *line;

    while (line = readline("$ "))
    {
        std::string line_str(line);
        free(line);
        HistoryManager::add_entry(line_str);

        std::vector<Command> cmd_list = parse_command_list(line_str);

        if (cmd_list.size() == 1)
        { // No piping
            redirect_and_execute(cmd_list[0]);
            continue;
        }

        int default_in = dup(STDIN_FILENO);
        int default_out = dup(STDOUT_FILENO);
        int default_err = dup(STDERR_FILENO);

        std::vector<int[2]> io_pipes(cmd_list.size() - 1);
        for (auto &io_pipe : io_pipes)
            pipe(io_pipe);

        std::vector<int[2]> process_io(cmd_list.size());
        process_io[0][0] = dup(default_in);
        process_io[cmd_list.size() - 1][1] = dup(default_out);

        for (int i = 0; i < cmd_list.size() - 1; i++)
        {
            process_io[i][1] = io_pipes[i][1];
            process_io[i + 1][0] = io_pipes[i][0];
        }

        for (int i = 0; i < cmd_list.size(); i++)
        {
            int pid = fork();

            if (pid < 0)
            {
                exit(1);
            }
            else if (pid == 0)
            {
                close(default_in);
                close(default_out);
                close(default_err);
                dup2(process_io[i][0], STDIN_FILENO);
                dup2(process_io[i][1], STDOUT_FILENO);
                dup2(process_io[i][1], STDERR_FILENO);

                for (int j = 0; j < cmd_list.size(); j++)
                {
                    close(process_io[j][0]), close(process_io[j][1]);
                }
                redirect_and_execute(cmd_list[i]);
                exit(0);
            }
            else
            {
                close(process_io[i][1]);
                close(process_io[i][0]);
            }
        }

        while (wait(NULL) > 0)
            ;

        dup2(default_in, STDIN_FILENO);
        dup2(default_out, STDOUT_FILENO);
        dup2(default_err, STDERR_FILENO);
    }

    return 0;
}