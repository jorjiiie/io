#include "cmd.hxx"

#include "generate.hxx"

int main(int argc, char *argv[]) {
  auto command = cmd::group("io", //
                            cmd::sub("generate", generate::command));

  cmd::run(command, argc, argv);
}
