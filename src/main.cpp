#include <FastLED.h>
#include <StateMachine.h>

#define LED_PIN 2
#define NUM_LEDS 28 // 71

#define WIDTH 4
#define HEIGHT 7

CRGB LED_ARRAY[NUM_LEDS];
int BRIGHTNESS = 100;
StateMachine *program;
struct AnimationBuilder
{
  StateMachine *machine;

  AnimationBuilder(StateMachine *m = new IdentityMachine())
      : machine(m) {}

  int get_index(int x, int y) const
  {
    if (y % 2 == 0)
    {
      return y * WIDTH + x;
    }
    else
    {
      return y * WIDTH + (WIDTH - 1 - x);
    }
  }

  AnimationBuilder then(StateMachine *next) const
  {
    return AnimationBuilder(new Then(machine, next));
  }

  AnimationBuilder group(std::function<AnimationBuilder(const AnimationBuilder &)> b) const
  {
    auto m = b(AnimationBuilder()).build();
    return then(new Group(m));
  }

  AnimationBuilder any(std::function<AnimationBuilder(const AnimationBuilder &)> b1, std::function<AnimationBuilder(const AnimationBuilder &)> b2) const
  {
    auto m1 = b1(AnimationBuilder()).build();
    auto m2 = b2(AnimationBuilder()).build();
    return then(new Any(m1, m2));
  }

  AnimationBuilder all(std::function<AnimationBuilder(const AnimationBuilder &)> b1, std::function<AnimationBuilder(const AnimationBuilder &)> b2) const
  {
    auto m1 = b1(AnimationBuilder()).build();
    auto m2 = b2(AnimationBuilder()).build();
    return then(new All(m1, m2));
  }

  AnimationBuilder race(std::function<AnimationBuilder(const AnimationBuilder &)> b1, std::function<AnimationBuilder(const AnimationBuilder &)> b2) const
  {
    auto m1 = b1(AnimationBuilder()).build();
    auto m2 = b2(AnimationBuilder()).build();
    return then(new Race(m1, m2));
  }

  AnimationBuilder forkJoin(
      std::function<AnimationBuilder(const AnimationBuilder &)> mainFn,
      std::function<AnimationBuilder(const AnimationBuilder &)> sideFn) const
  {
    auto mainB = mainFn(AnimationBuilder()).build();
    auto sideB = sideFn(AnimationBuilder()).build();
    return then(new ForkJoin(mainB, sideB));
  }

  AnimationBuilder call(std::function<void()> fn) const
  {
    return then(new Call(fn));
  }

  AnimationBuilder callIf(
      std::function<bool()> pred,
      std::function<void()> fn) const
  {
    return then(new Call([pred, fn]()
                         {
      if (pred()) fn(); }));
  }

  AnimationBuilder effect(std::function<void()> fn) const
  {
    return then(new Effect(fn));
  }

  AnimationBuilder wait(unsigned long ms) const
  {
    return then(new Wait(ms));
  }

  AnimationBuilder repeat(int n) const
  {
    return then(new Repeat(n, machine));
  }

  AnimationBuilder repeat(std::function<AnimationBuilder(const AnimationBuilder &, const int &)> f, int n) const
  {
    AnimationBuilder result = AnimationBuilder();
    int i = 0;
    while (i < n)
    {
      auto action = f(result.machine, i).build();
      result = result.then(action);
      i++;
    }
    return then(result.machine);
  }

  AnimationBuilder repeatUntil(std::function<bool()> p) const
  {
    return then(new RepeatUntil(p, machine));
  }

  AnimationBuilder setBrightness(int b) const
  {
    return call([this, b]()
                { BRIGHTNESS = b; });
  }

  AnimationBuilder setPixel(int pos, CRGB color) const
  {
    return call([this, pos, color]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = color; });
  }

  AnimationBuilder slice(CRGB color, int start, int end) const
  {
    return call([this, color, start, end]()
                {
      if (start >= 0 && end <= NUM_LEDS && start < end) {
        for (int i = start; i < end; i++) {
          LED_ARRAY[i] = color;
        }
      } });
  }

  AnimationBuilder unsetPixel(int pos) const
  {
    return call([this, pos]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = CRGB::Black; });
  }

  AnimationBuilder clear() const
  {
    return call([this]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, CRGB::Black); });
  }

  AnimationBuilder fill(CRGB color) const
  {
    return call([this, color]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, color); });
  }

  AnimationBuilder fadeBy(uint8_t amount) const
  {
    return effect([this, amount]()
                  { fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, amount); });
  }

  AnimationBuilder glitch() const
  {
    return effect([this]()
                  {
      if (random8() > 240) {
        int idx = random16(NUM_LEDS);
        LED_ARRAY[idx] = CRGB::White;
      } });
  }

  AnimationBuilder rainbow() const
  {
    return effect([this]()
                  { fl::fill_rainbow(LED_ARRAY, NUM_LEDS, 0, 7); });
  }

  AnimationBuilder pride() const
  {
    return effect([this]()
                  {
                    uint16_t sPseudotime = 0;
                    uint16_t sLastMillis = 0;
                    uint16_t sHue16 = 0;

                    uint8_t sat8 = beatsin88(87, 220, 250);
                    uint8_t brightdepth = beatsin88(341, 96, 224);
                    uint16_t brightnessthetainc16 = beatsin88(203, (25 * 256), (40 * 256));
                    uint8_t msmultiplier = beatsin88(147, 23, 60);

                    uint16_t hue16 = sHue16;
                    uint16_t hueinc16 = beatsin88(113, 1, 3000);

                    uint16_t ms = millis();
                    uint16_t deltams = ms - sLastMillis;
                    sLastMillis = ms;
                    sPseudotime += deltams * msmultiplier;
                    sHue16 += deltams * beatsin88(400, 5, 9);
                    uint16_t brightnesstheta16 = sPseudotime;

                    for (uint16_t i = 0; i < NUM_LEDS; i++) {
                      hue16 += hueinc16;
                      uint8_t hue8 = hue16 / 256;

                      brightnesstheta16 += brightnessthetainc16;
                      uint16_t b16 = sin16(brightnesstheta16) + 32768;

                      uint16_t bri16 = (uint32_t)((uint32_t)b16 * (uint32_t)b16) / 65536;
                      uint8_t bri8 = (uint32_t)(((uint32_t)bri16) * brightdepth) / 65536;
                      bri8 += (255 - brightdepth);

                      CRGB newcolor = CHSV(hue8, sat8, bri8);

                      uint16_t pixelnumber = i;
                      pixelnumber = (NUM_LEDS - 1) - pixelnumber;

                      nblend(LED_ARRAY[pixelnumber], newcolor, 64);
                    } });
  }

  AnimationBuilder juggle() const
  {
    return any(
        [](const AnimationBuilder &builder)
        {
          return builder.fadeBy(55);
        },
        [](const AnimationBuilder &builder)
        {
          return builder.effect([]()
                                {
                                  uint8_t dothue = 0;
                                  for (int i = 0; i < 8; i++) {
                                    LED_ARRAY[beatsin16(i + 7, 0, NUM_LEDS - 1)] |= CHSV(dothue, 200, 255);
                                    dothue += 32;
                                  } });
        });
  }

  AnimationBuilder sliceJuggle(int start, int end) const
  {
    return any(
        [](const AnimationBuilder &builder)
        {
          return builder.fadeBy(55);
        },
        [start, end](const AnimationBuilder &builder)
        {
          return builder.effect([start, end]()
                                {
                                  uint8_t dothue = 0;
                                  for (int i = 0; i < 8; i++) {
                                    LED_ARRAY[beatsin16(i + 7, start, end - 1)] |= CHSV(dothue, 200, 255);
                                    dothue += 32;
                                  } });
        });
  }

  AnimationBuilder draw_line_h(int y, CRGB color) const
  {
    return call([this, y, color]()
                {
                    for (int x = 0; x < WIDTH; x++) {
                      int idx = get_index(x, y);
                      LED_ARRAY[idx] = color;
                    } });
  }

  AnimationBuilder draw_line_v(int x, CRGB color) const
  {
    return call([this, x, color]()
                {
                    for (int y = 0; y < HEIGHT; y++) {
                      int idx = get_index(x, y);
                      LED_ARRAY[idx] = color;
                    } });
  }

  StateMachine *build() const
  {
    return machine;
  }

  void apply() const
  {
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.show();
    FastLED.delay(60);
  }
};

AnimationBuilder animation;

void setup()
{
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(LED_ARRAY, NUM_LEDS);

  program = animation
                .fill(CRGB::OrangeRed)
                .wait(4000)

                .group([](const AnimationBuilder &rainbowGroupH)
                       { return rainbowGroupH
                             .repeat([](const AnimationBuilder &horizontal_rainbow, const int &i)
                                     {
                                        CRGB rainbowColors[7] = {CRGB::Red, CRGB::Orange, CRGB::Yellow, CRGB::Green, CRGB::Blue, CRGB::Indigo, CRGB::Violet};
                                        return horizontal_rainbow
                                            .draw_line_h(i, rainbowColors[i])
                                            .wait(300); },
                                     7)
                             .clear()
                             .repeat(4); })

                .group([](const AnimationBuilder &rainbowGroupV)
                       { return rainbowGroupV
                             .repeat([](const AnimationBuilder &vertical_rainbow, const int &i)
                                     {
                                        CRGB rainbowColors[4] = {CRGB::Red, CRGB::Orange, CRGB::Indigo, CRGB::Violet};
                                        return vertical_rainbow
                                            .draw_line_v(i, rainbowColors[i])
                                            .wait(300); },
                                     4)
                             .clear()
                             .repeat(7); })

                .race(
                    [](const AnimationBuilder &fst)
                    {
                      return fst.slice(CRGB::Green, 16, 28).wait(5000);
                    },
                    [](const AnimationBuilder &snd)
                    {
                      return snd.sliceJuggle(0, 16);
                    })

                .forkJoin(
                    [](const AnimationBuilder &main)
                    {
                      return main
                          .fill(CRGB::Orange)
                          .wait(3000)

                          .fill(CRGB::Red)
                          .wait(2000)
                          .fill(CRGB::White)
                          .wait(2000)
                          .fill(CRGB::Blue)
                          .wait(2000)
                          .repeat(3);
                    },
                    [](const AnimationBuilder &side)
                    {
                      return side.juggle();
                    })

                .clear()
                .wait(500)

                .race(
                    [](const AnimationBuilder &main)
                    {
                      return main
                          .slice(CRGB::Red, 16, 28)
                          .slice(CRGB::White, 8, 16)
                          .slice(CRGB::Blue, 0, 8)
                          .wait(8000);
                    },
                    [](const AnimationBuilder &side)
                    {
                      return side.wait(5000).fadeBy(100);
                    })

                .pride()

                .build();
}

void loop()
{
  if (program->busy)
  {
    program->update();
  }
  animation.apply();
}
