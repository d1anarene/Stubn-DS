#include "examples.hpp"

namespace scode {

namespace {

constexpr Text kNames[kExamples] = {Text::ExampleHello,     Text::ExampleTable, Text::ExampleColors,
                                    Text::ExampleMountains, Text::ExampleStars, Text::ExampleSteer};

}  // namespace

Text exampleName(int i) {
    return kNames[i < 0 ? 0 : (i >= kExamples ? kExamples - 1 : i)];
}

std::string exampleSource(int i, Language lang) {
    const std::string greeting(tr(lang, Text::HelloGreeting));
    switch (i) {
        case 0:
            return "# " + std::string(tr(lang, Text::ExampleHello)) +
                   "\n"
                   "print \"" +
                   greeting +
                   "\"\n"
                   "for i = 1 to 5\n"
                   "  color i + 1\n"
                   "  print i, \"" +
                   greeting +
                   "\"\n"
                   "end\n";
        case 1:
            return "# " + std::string(tr(lang, Text::ExampleTable)) +
                   "\n"
                   "n = 7\n"
                   "for i = 1 to 10\n"
                   "  print i, \"x\", n, \"=\", i * n\n"
                   "end\n";
        case 2:
            return "# " + std::string(tr(lang, Text::ExampleColors)) +
                   "\n"
                   "for i = 0 to 15\n"
                   "  x = i % 4 * 64\n"
                   "  y = i / 4 * 48\n"
                   "  rect x, y, 64, 48, i\n"
                   "end\n";
        case 3:
            return "# " + std::string(tr(lang, Text::ExampleMountains)) +
                   "\n"
                   "cls 11\n"
                   "rect 190, 18, 26, 26, 12\n"
                   "for x = 0 to 255\n"
                   "  h = 130 - abs(x % 80 - 40) * 3\n"
                   "  line x, 191, x, 191 - h, 8\n"
                   "  if h > 95\n"
                   "    line x, 191 - h, x, 96, 1\n"
                   "  end\n"
                   "end\n"
                   "rect 0, 172, 256, 20, 3\n";
        case 4:
            return "# " + std::string(tr(lang, Text::ExampleStars)) +
                   "\n"
                   "cls 0\n"
                   "while 1\n"
                   "  c = 1 + rnd(2) * 11\n"
                   "  plot rnd(256), rnd(192), c\n"
                   "  wait 1\n"
                   "end\n";
        default:
            return "# " + std::string(tr(lang, Text::SteerHint)) +
                   "\n"
                   "cls 0\n"
                   "x = 126\n"
                   "y = 100\n"
                   "while 1\n"
                   "  k = key()\n"
                   "  if k = 1\n"
                   "    x = x - 2\n"
                   "  end\n"
                   "  if k = 2\n"
                   "    x = x + 2\n"
                   "  end\n"
                   "  if k = 3\n"
                   "    y = y - 2\n"
                   "  end\n"
                   "  if k = 4\n"
                   "    y = y + 2\n"
                   "  end\n"
                   "  rect x, y, 4, 4, 5 + rnd(2) * 7\n"
                   "  wait 1\n"
                   "end\n";
    }
}

}  // namespace scode
