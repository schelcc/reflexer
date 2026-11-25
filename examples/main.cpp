#include <cassert>
#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <iterator>
#include <meta>
#include <optional>
#include <print>
#include <ranges>
#include <string>
#include <string_view>

#include <reflexer/generator.hpp>
#include <reflexer/iter.hpp>
#include <reflexer/map.hpp>
#include <reflexer/rules.hpp>
#include <reflexer/set.hpp>

using Pattern = std::string_view;
struct Language {
  static constexpr Pattern IDENTIFIER = "[a-zA-Z_][a-zA-Z0-9_]*";
  static constexpr Pattern KW_IF = "if";
  static constexpr Pattern KW_WHILE = "while";
  static constexpr Pattern LITERAL_INT = "[-+]?[0-9]+";
  static constexpr Pattern LITERAL_DBL =
      R"~([-+]?([0-9]*\.[0-9]+)|([0-9]+\.))~";
};

consteval Reflexer::Generator::DFAView make_language() {
  constexpr auto acc_ctx = std::meta::access_context::unchecked();
  constexpr auto members = std::define_static_array(
      std::meta::static_data_members_of(^^Language, acc_ctx));

  std::string pattern = "";

  template for (constexpr auto m : auto(members)) {
    pattern += ("((" + std::string([:m:]) + ")" +
                Reflexer::Generator::END_CHAR + ")|");
  }

  pattern.pop_back();

  auto [root, ctx] = Reflexer::Generator::ParseExpr(pattern);

  Reflexer::Generator::SolveTree(ctx.rules, ctx.pos_set, root);
  auto [transitions, acc] = Reflexer::Generator::BuildDFA(ctx, root);

  return {std::define_static_array(std::move(transitions)),
          std::define_static_array(std::move(acc))};
}

std::optional<size_t> simple_tokenize(std::string const &s,
                                      Reflexer::Generator::DFAView const &dfa) {
  int state = 0;

  for (char c : s) {
    if (state == -1)
      return std::nullopt;

    std::println("\t- in {}, {:?} -> {}", state, c, dfa.transitions[state][c]);

    state = dfa.transitions[state][c];
  }

  if (state == -1)
    return std::nullopt;

  for (auto const &[acc_state, pat_id] : dfa.accepting_states) {
    if (acc_state == state)
      return pat_id;
  }

  return std::nullopt;
}

template <class T, class U>
concept WeaklyEqualityComparableWith = requires(
    const std::remove_reference_t<T> &t, const std::remove_reference_t<U> &u) {
  bool(t == u);
  bool(t != u);
  bool(u == u);
  bool(u != t);
};

struct StupidHasher {
  constexpr size_t operator()(size_t const s) { return s; }
};

int main(int argc, char *argv[]) {
  using namespace Reflexer::Generator;
  using namespace Reflexer;

  // using Iter = SkippingIterator<size_t>;
  // static_assert(std::semiregular<Iter>);
  // static_assert(std::weakly_incrementable<Iter>);
  // static_assert(std::input_or_output_iterator<Iter>);
  // static_assert(WeaklyEqualityComparableWith<Iter, Iter>);
  // static_assert(std::sentinel_for<Iter, Iter>);
  // static_assert(std::ranges::range<Set<std::size_t>>);
  // static_assert(std::indirectly_readable<Iter>);
  // static_assert(std::ranges::input_range<Set<std::size_t>>);

  // if consteval {
  //   int a = 5;
  //   std::reference_wrapper<int> b = std::ref(a);
  //   b.get() = 6;
  // };

  // std::vector<size_t> values = {100, 200, 300, 400, 100, 500};

  // Set<size_t> bar{};
  // static_assert(
  //     std::assignable_from<Set<size_t>::Iterator &, Set<size_t>::Iterator>);
  // static_assert(std::sentinel_for<Set<size_t>::Iterator,
  // decltype(bar.end())>);
  // bar.insert(5);
  // bar.insert(2);
  // bar.insert(3);
  // bar.insert_range(std::move(values));
  // auto it = bar.begin();
  // assert(it.inrange());
  // assert((++it).inrange());
  // assert((++it).inrange());

  // std::views::transform(bar, [](size_t i) { std::println("{}", i); });
  // std::ranges::for_each(bar, [](auto &&i) { std::println("{}", i); });
  // std::vector<size_t> abc{};
  // abc.append_range(bar);

  // Map<size_t, size_t, StupidHasher> foo{};
  // foo.insert(5, 100000);
  // assert(foo.contains(5));
  // assert(!foo.contains(4));
  // assert(!foo.insert_or_update(5, 100));
  // assert(foo.insert_or_update(10ul, 1000));
  // assert(foo.insert_or_update(9ul, 1000));
  // assert(foo.insert_or_update(6ul, 1000));
  // assert(foo.insert_or_update(8ul, 1000));
  // std::optional<std::size_t &> entry = foo.at(5);
  // assert(entry.has_value());
  // auto &e = entry.value();
  // e = 600;
  // assert(foo.at_throwing(5) == 600);
  // assert(!foo.at(7).has_value());
  // std::ranges::for_each(
  //     foo, [](auto const &p) { std::println("{},{}", p.first, p.second); });

  // std::string pattern = "";
  // for (size_t i = 1; i < argc; ++i) {
  //   std::println("Adding pattern {}", argv[i]);
  //   pattern.append(std::format("(({}){})|", argv[i], END_CHAR));
  // }
  // pattern.pop_back();

  // auto [root, ctx] = ParseExpr(pattern);

  // std::println("Full expr: {}", pattern);
  // std::println("Parsed expression: \n{}",
  //              Reflexer::Rules::SexpRepr(ctx.rules, root));

  // Reflexer::Rules::Rule &root_rule = SolveTree(ctx.rules, ctx.pos_set, root);
  // std::println("Solved tree");

  constexpr DFAView dfa_view = make_language();
  std::println("Num States: {}", dfa_view.transitions.size());
  std::println("Num acc. states: {}", dfa_view.accepting_states.size());

  auto test_input = [&dfa_view](std::string const &s,
                                std::optional<size_t> exp_pat_id) -> bool {
    std::println("-----");
    std::println("Input: {}", s);
    std::print("Expecting: ");
    if (exp_pat_id)
      std::println("Pattern ID {}", *exp_pat_id);
    else
      std::println("Invalid token");

    auto res = simple_tokenize(s, dfa_view);
    std::print("Saw: ");
    if (res)
      std::println("Pattern ID {}", *res);
    else
      std::println("Invalid token");

    return exp_pat_id == res;
  };
  size_t idx = 0;
  for (auto const &transitions : dfa_view.transitions) {
    std::println("State: {}", idx++);
    char c = 0;
    for (int transition : transitions) {
      if (transition >= 0)
        std::println("\t{:?} -> {}", c, transition);
      c++;
    }
  }

  std::println("Accepting states: ");
  for (auto [state, pattern_id] : dfa_view.accepting_states)
    std::println("\t- state {} marks pattern {}", state, pattern_id);

  assert(test_input("123456", 3));
  assert(test_input("+123456", 3));
  assert(test_input("-123456", 3));
  assert(test_input("-.123456", 4));
  assert(test_input("+.123456", 4));
  assert(test_input(".123456", 4));
  assert(test_input("123456.", 4));

  // DFA dfa = BuildDFA(ctx, root);

  // std::println("Built DFA");
  return 0;
}
