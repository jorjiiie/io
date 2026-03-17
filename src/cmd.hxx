#pragma once
#include <cstdlib>
#include <functional>
#include <iostream>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace cmd {

using argv_t = std::span<char *>;

// --- string conversion ---

template <typename T> T from_string(std::string_view s) {
  if constexpr (std::is_same_v<T, std::string>)
    return std::string{s};
  else {
    T v;
    std::istringstream{std::string{s}} >> v;
    return v;
  }
}

template <typename T> constexpr const char *type_name() {
  if constexpr (std::is_same_v<T, int>)
    return "INT";
  else if constexpr (std::is_same_v<T, float>)
    return "FLOAT";
  else if constexpr (std::is_same_v<T, double>)
    return "DOUBLE";
  else if constexpr (std::is_same_v<T, std::string>)
    return "STRING";
  else
    return "VALUE";
}

// --- helpers ---

namespace detail {

inline auto no_pad = [](std::ostream &) {};

inline auto indent(auto parent) {
  return [=](std::ostream &os) {
    parent(os);
    os << "  ";
  };
}

inline auto box_line(auto parent) {
  return [=](std::ostream &os) {
    parent(os);
    os << "│ ";
  };
}

using default_pad_t = decltype(indent(no_pad));

} // namespace detail

// --- param descriptors ---

// Default storage: use string_view for string types so Opt stays constexpr.
template <typename T> struct dflt_storage {
  using type = T;
};
template <> struct dflt_storage<std::string> {
  using type = std::string_view;
};
template <typename T> using dflt_storage_t = typename dflt_storage<T>::type;

template <typename T> struct Opt {
  using value_type = T;
  std::string_view name;
  std::string_view desc;
  std::optional<dflt_storage_t<T>> dflt;

  T parse(argv_t args) const {
    for (std::size_t i = 1; i + 1 < args.size(); ++i)
      if (name == args[i])
        return from_string<T>(args[i + 1]);
    if (dflt)
      return T{*dflt};
    throw std::runtime_error(
        std::string{"missing required option: "}.append(name));
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    pad(os);
    os << name << " <" << type_name<T>() << ">";
    if (!desc.empty())
      os << "\t" << desc;
    if (dflt) {
      os << " (default: ";
      if constexpr (std::is_same_v<T, std::string>)
        os << '"' << *dflt << '"';
      else
        os << *dflt;
      os << ")";
    } else {
      os << " (required)";
    }
    os << "\n";
  }
};

struct Flag {
  using value_type = bool;
  std::string_view name;
  std::string_view desc;

  [[nodiscard]] bool parse(argv_t args) const {
    for (std::size_t i = 1; i < args.size(); ++i)
      if (name == args[i])
        return true;
    return false;
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    pad(os);
    os << name;
    if (!desc.empty())
      os << "\t\t" << desc;
    os << "\n";
  }
};

// --- composable parsers ---

template <typename... Ps> struct All {
  using value_type = std::tuple<typename Ps::value_type...>;
  std::tuple<Ps...> parsers;

  value_type parse(argv_t args) const {
    return std::apply(
        [&](auto const &...p) { return value_type{p.parse(args)...}; },
        parsers);
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    std::apply([&](auto const &...p) { (p.print_help(os, pad), ...); },
               parsers);
  }
};

template <typename S, typename... Ps> struct ParseAs {
  using value_type = S;
  All<Ps...> inner;

  S parse(argv_t args) const {
    return std::apply(
        [](auto &&...vals) { return S{std::forward<decltype(vals)>(vals)...}; },
        inner.parse(args));
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    inner.print_help(os, pad);
  }
};

template <typename S, typename... Ps>
constexpr auto parse_as(Ps... ps) -> ParseAs<S, Ps...> {
  return {All<Ps...>{std::tuple{std::move(ps)...}}};
}

// --- sum type parsers ---

template <typename V, typename P> struct Clause {
  using value_type = std::optional<V>;
  std::string_view gate;
  P inner;

  value_type parse(argv_t args) const {
    for (std::size_t i = 1; i < args.size(); ++i)
      if (gate == args[i])
        return V{inner.parse(args)};
    return std::nullopt;
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    pad(os);
    os << gate << "\n";
    inner.print_help(os, detail::indent(pad));
  }
};

template <typename V, typename P>
constexpr auto clause(std::string_view gate, P parser) -> Clause<V, P> {
  return {gate, std::move(parser)};
}

template <typename V, typename... Cs> struct ChooseOne {
  using value_type = V;
  std::string_view label;
  std::tuple<Cs...> clauses;

  V parse(argv_t args) const {
    std::optional<V> result;
    std::apply(
        [&](auto const &...c) {
          (([&] {
             if (auto v = c.parse(args)) {
               if (result)
                 throw std::runtime_error(
                     std::string{"mutually exclusive: "}.append(label));
               result = std::move(*v);
             }
           }()),
           ...);
        },
        clauses);
    if (!result)
      throw std::runtime_error(
          std::string{"must choose one of: "}.append(label));
    return std::move(*result);
  }

  template <typename Pad = detail::default_pad_t>
  void print_help(std::ostream &os,
                  Pad pad = detail::indent(detail::no_pad)) const {
    os << "\n";
    pad(os);
    os << "┌ " << label << " (choose one):\n";
    auto boxed = detail::box_line(pad);
    std::apply([&](auto const &...c) { (c.print_help(os, boxed), ...); },
               clauses);
    pad(os);
    os << "└\n";
  }
};

template <typename V, typename... Cs>
constexpr auto choose_one(std::string_view label, Cs... cs)
    -> ChooseOne<V, Cs...> {
  return {label, std::tuple{std::move(cs)...}};
}

// --- param builders ---

template <typename T>
constexpr Opt<T> opt(std::string_view name, std::string_view desc = "") {
  return {name, desc, std::nullopt};
}

template <typename T>
constexpr Opt<T> opt(std::string_view name, std::string_view desc,
                     dflt_storage_t<T> dflt) {
  return {name, desc, std::move(dflt)};
}

constexpr Flag flag(std::string_view name, std::string_view desc = "") {
  return {.name = name, .desc = desc};
}

// --- Command type ---

struct Command {
  std::string summary;
  std::function<void(argv_t)> exec;
  std::function<void(std::ostream &, std::string_view prog)> help;
};

// --- Sub (named subcommand) ---

struct Sub {
  std::string name;
  const Command *command;
};

inline Sub sub(std::string name, const Command &cmd) {
  return {.name = std::move(name), .command = &cmd};
}

// --- basic: leaf command with continuation ---

namespace detail {

template <typename Tuple, std::size_t... Is>
auto parse_params(argv_t args, const Tuple &params,
                  std::index_sequence<Is...>) {
  return std::tuple{std::get<Is>(params).parse(args)...};
}

template <typename Pad, typename Tuple, std::size_t... Is>
void print_params_help(std::ostream &os, const Tuple &params,
                       std::index_sequence<Is...>, Pad pad) {
  (std::get<Is>(params).print_help(os, pad), ...);
}

template <typename Tuple, std::size_t... Is>
void print_params_help(std::ostream &os, const Tuple &params,
                       std::index_sequence<Is...>) {
  auto pad = indent(no_pad);
  (std::get<Is>(params).print_help(os, pad), ...);
}

inline bool is_help_flag(std::string_view arg) {
  return arg == "--help" || arg == "-h";
}

template <typename Tuple, std::size_t... Is>
bool check_help(argv_t args, std::ostream &os, std::string_view prog,
                std::string_view summary, const Tuple &params,
                std::index_sequence<Is...> seq) {
  for (std::size_t i = 1; i < args.size(); ++i) {
    if (is_help_flag(args[i])) {
      os << prog;
      if (!summary.empty())
        os << " — " << summary;
      os << "\n\nOptions:\n";
      print_params_help(os, params, seq);
      os << "  --help, -h\t\tShow this help message\n";
      return true;
    }
  }
  return false;
}

} // namespace detail

template <typename F, typename... Params>
  requires std::invocable<F, typename Params::value_type...>
Command basic(std::string summary, F callback, Params... params) {
  auto all = std::tuple{std::move(params)...};
  constexpr auto seq = std::make_index_sequence<sizeof...(Params)>{};

  return Command{
      .summary = summary,
      .exec =
          [summary, all, callback, seq](argv_t args) mutable {
            if (detail::check_help(args, std::cout, args[0], summary, all,
                                   seq)) {
              std::exit(0);
            }
            try {
              auto values = detail::parse_params(args, all, seq);
              std::apply(callback, values);
            } catch (std::runtime_error const &e) {
              std::cerr << args[0] << ": " << e.what() << "\n\n";
              detail::print_params_help(std::cerr, all, seq);
              std::cerr << "  --help, -h\t\tShow this help message\n";
              std::exit(1);
            }
          },
      .help =
          [summary, all, seq](std::ostream &os, std::string_view prog) {
            os << prog;
            if (!summary.empty())
              os << " — " << summary;
            os << "\n\nOptions:\n";
            detail::print_params_help(os, all, seq);
            os << "  --help, -h\t\tShow this help message\n";
          },
  };
}

// --- group: subcommand dispatch ---

namespace detail {

inline void print_group_help(std::ostream &os, std::string_view prog,
                             std::string_view summary,
                             const std::vector<Sub> &subs) {
  os << prog;
  if (!summary.empty())
    os << " — " << summary;
  os << "\n\nSubcommands:\n";
  for (auto &s : subs)
    os << "  " << s.name << "\t\t" << s.command->summary << "\n";
  os << "\nUse '" << prog << " <subcommand> --help' for more information.\n";
}

inline Command make_group(std::string summary, std::vector<Sub> subs) {
  return Command{
      .summary = summary,
      .exec =
          [summary, subs](argv_t args) {
            if (args.size() < 2) {
              print_group_help(std::cerr, args[0], summary, subs);
              std::exit(1);
            }

            std::string_view subcmd = args[1];
            if (is_help_flag(subcmd)) {
              print_group_help(std::cout, args[0], summary, subs);
              std::exit(0);
            }

            for (auto &s : subs) {
              if (s.name == subcmd) {
                s.command->exec(args.subspan(1));
                return;
              }
            }

            std::cerr << args[0] << ": unknown subcommand '" << subcmd
                      << "'\n\nAvailable subcommands:\n";
            for (auto &s : subs)
              std::cerr << "  " << s.name << "\t\t" << s.command->summary
                        << "\n";
            std::exit(1);
          },
      .help =
          [summary, subs](std::ostream &os, std::string_view prog) {
            print_group_help(os, prog, summary, subs);
          },
  };
}

} // namespace detail

template <typename... Subs> Command group(std::string summary, Subs... subs) {
  std::vector<Sub> v;
  (v.push_back(std::move(subs)), ...);
  return detail::make_group(std::move(summary), std::move(v));
}

// --- run: entry point ---

inline void run(const Command &cmd, int argc, char *argv[]) {
  cmd.exec(argv_t{argv, static_cast<std::size_t>(argc)});
}

} // namespace cmd
