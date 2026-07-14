#include <FastLED.h>

#define NUM_LEDS 71
#define LED_PIN 2

CRGB LED_ARRAY[NUM_LEDS];

struct StateMachine
{
  bool busy = true;

  virtual void update() = 0;

  virtual void reset()
  {
    busy = true;
  }

  virtual ~StateMachine() {}
};

struct IdentityMachine : StateMachine
{
  void update() override
  {
    this->busy = false;
  }
};

struct Then : StateMachine
{
  StateMachine *a;
  StateMachine *b;
  StateMachine *current;

  Then(StateMachine *s1, StateMachine *s2)
      : a(s1), b(s2), current(s1) {}

  void update() override
  {
    if (!this->busy)
      return;

    current->update();

    if (!current->busy)
    {
      if (current == a)
        current = b;
      else
        this->busy = false;
    }
  }

  void reset() override
  {
    a->reset();
    b->reset();
    current = a;
    this->busy = true;
  }
};

struct Group : StateMachine
{
  StateMachine *a;

  Group(StateMachine *s1)
      : a(s1) {}

  void update() override
  {
    if (!this->busy)
      return;

    a->update();

    if (!a->busy)
    {
      this->busy = false;
    }
  }

  void reset() override
  {
    a->reset();
    this->busy = true;
  }
};

struct Any : StateMachine
{
  StateMachine *a;
  StateMachine *b;

  Any(StateMachine *s1, StateMachine *s2)
      : a(s1), b(s2) {}

  void update() override
  {
    if (!this->busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    this->busy = (a->busy || b->busy);
  }

  void reset() override
  {
    a->reset();
    b->reset();
    this->busy = true;
  }
};

struct All : StateMachine
{
  StateMachine *a;
  StateMachine *b;

  All(StateMachine *s1, StateMachine *s2)
      : a(s1), b(s2) {}

  void update() override
  {
    if (!this->busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    this->busy = (a->busy && b->busy);
  }

  void reset() override
  {
    a->reset();
    b->reset();
    this->busy = true;
  }
};

struct Race : StateMachine
{
  StateMachine *a;
  StateMachine *b;

  Race(StateMachine *s1, StateMachine *s2)
      : a(s1), b(s2) {}

  void update() override
  {
    if (!this->busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    if (!a->busy || !b->busy)
    {
      a->busy = false;
      b->busy = false;
      this->busy = false;
    }
  }

  void reset() override
  {
    a->reset();
    b->reset();
    this->busy = true;
  }
};

struct ForkJoin : StateMachine
{
  StateMachine *mainBranch;
  StateMachine *sideBranch;

  ForkJoin(StateMachine *mainB, StateMachine *sideB)
      : mainBranch(mainB), sideBranch(sideB) {}

  void update() override
  {
    if (!this->busy)
      return;

    if (sideBranch->busy)
      sideBranch->update();

    if (mainBranch->busy)
      mainBranch->update();

    if (!mainBranch->busy)
      this->busy = false;
  }

  void reset() override
  {
    mainBranch->reset();
    sideBranch->reset();
    this->busy = true;
  }
};

struct Repeat : StateMachine
{
  StateMachine *inner;
  int count, current = 0;

  Repeat(int c, StateMachine *m)
      : count(c), inner(m) {}

  void update() override
  {
    if (current < count)
    {
      inner->update();
      if (!inner->busy)
      {
        current++;
        if (current < count)
          inner->reset();
      }
    }
    else
    {
      this->busy = false;
    }
  }

  void reset() override
  {
    current = 0;
    inner->reset();
    this->busy = true;
  }
};

struct RepeatUntil : StateMachine
{
  StateMachine *inner;
  std::function<bool()> predicate;

  RepeatUntil(std::function<bool()> p, StateMachine *m)
      : predicate(p), inner(m)
  {
    this->busy = true;
  }

  void update() override
  {
    if (!this->busy)
      return;

    inner->update();

    if (!inner->busy)
    {
      if (predicate())
      {
        inner->reset();
      }
      else
      {
        this->busy = false;
      }
    }
  }

  void reset() override
  {
    inner->reset();
    this->busy = true;
  }
};

struct Wait : StateMachine
{
  unsigned long duration, start;
  bool running = false;

  Wait(unsigned long ms)
      : duration(ms) {}

  void update() override
  {
    if (!this->busy)
      return;

    if (!running)
    {
      start = millis();
      running = true;
    }

    if (millis() - start >= duration)
    {
      this->busy = false;
      running = false;
    }
  }
};

struct Call : StateMachine
{
  std::function<void()> fn;

  Call(std::function<void()> f)
      : fn(f) {}

  void update() override
  {
    fn();
    this->busy = false;
  }

  void reset() override
  {
    this->busy = true;
  }
};

struct Effect : StateMachine
{
  std::function<void()> fn;

  Effect(std::function<void()> f)
      : fn(f) {}

  void update() override
  {
    fn();
    this->busy = true;
  }
};

struct CometMachine : StateMachine
{
  float pos, speed, start;
  CRGB color;
  CometMachine(CRGB clr, float spd, float st = 0)
      : color(clr), pos(st), speed(spd), start(st) {}

  void update() override
  {
    if (!this->busy)
      return;

    pos += speed;
    int head = (int)pos;

    if (head >= 0 && head < NUM_LEDS)
      LED_ARRAY[head] = color;

    if ((speed > 0 && pos >= NUM_LEDS) || (speed < 0 && pos < 0))
      this->busy = false;
  }

  void reset() override
  {
    pos = start;
    this->busy = true;
  }
};

struct AnimationBuilder
{
  StateMachine *machine;

  AnimationBuilder(StateMachine *m = new IdentityMachine())
      : machine(m) {}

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

  AnimationBuilder setPixel(int pos, CRGB color) const
  {
    return call([pos, color]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = color; });
  }

  AnimationBuilder slice(CRGB color, int start = 0, int end = NUM_LEDS) const
  {
    return call([color, start, end]()
                {
      if (start >= 0 && end <= NUM_LEDS) {
        for (int i = start; i < end; i++) {
          LED_ARRAY[i] = color;
        }
      } });
  }

  AnimationBuilder unsetPixel(int pos) const
  {
    return call([pos]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = CRGB::Black; });
  }

  AnimationBuilder clear() const
  {
    return call([]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, CRGB::Black); });
  }

  AnimationBuilder fill(CRGB color) const
  {
    return call([color]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, color); });
  }

  AnimationBuilder fadeBy(uint8_t amount) const
  {
    return effect([amount]()
                  { fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, amount); });
  }

  AnimationBuilder glitch() const
  {
    return effect([]()
                  {
      if (random8() > 240) {
        int idx = random16(NUM_LEDS);
        LED_ARRAY[idx] = CRGB::White;
      } });
  }

  AnimationBuilder rainbow() const
  {
    return effect([]()
                  { fl::fill_rainbow(LED_ARRAY, NUM_LEDS, 0, 7); });
  }

  AnimationBuilder pride() const
  {
    return effect([]()
                  {
                    uint16_t sPseudotime = 0;
                    uint16_t sLastMillis = 0;
                    uint16_t sHue16 = 0;

                    uint8_t sat8 = beatsin88(87, 220, 250);
                    uint8_t brightdepth = beatsin88(341, 96, 224);
                    uint16_t brightnessthetainc16 = beatsin88(203, (25 * 256), (40 * 256));
                    uint8_t msmultiplier = beatsin88(147, 23, 60);

                    uint16_t hue16 = sHue16;  //gHue * 256;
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

  AnimationBuilder comet(CRGB color, float speed, float start = 0) const
  {
    return then(new CometMachine(color, speed, start));
  }

  StateMachine *build() const
  {
    return machine;
  }

  void apply() const
  {
    FastLED.setBrightness(100);
    FastLED.show();
    FastLED.delay(60);
  }
};

StateMachine *program;
AnimationBuilder animation;

void setup()
{
  // put your setup code here, to run once:
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(LED_ARRAY, NUM_LEDS);

  bool isTrue = []()
  {
    return true;
  };

  program = animation
                .repeat(
                    [](const AnimationBuilder &builder, int i)
                    {
                      return builder.slice(CRGB::Red, 0, 25).slice(CRGB::White, 25, 45).slice(CRGB::Blue, 45, 71).wait(5000 / (i + 1)).fill(CRGB::Orange);
                    },
                    5)

                .forkJoin(
                    [](const AnimationBuilder &builder)
                    {
                      return builder
                          .setPixel(0, CHSV(50, 255, 255))
                          .wait(250)
                          .setPixel(1, CHSV(55, 255, 255))
                          .wait(250)
                          .setPixel(2, CHSV(60, 255, 255))
                          .wait(250)
                          .setPixel(3, CHSV(60, 255, 255))
                          .wait(250)
                          .setPixel(4, CHSV(60, 255, 255))
                          .wait(250)
                          .clear()

                          .any(
                              [](const AnimationBuilder &builder)
                              {
                                return builder.slice(CRGB::Green, 0, 20).wait(500).clear().wait(500).repeat(3);
                              },
                              [](const AnimationBuilder &builder)
                              {
                                return builder.wait(100).slice(CRGB::Purple, 51, 71).wait(500).clear().wait(500).repeat(6);
                              })
                          .clear();
                    },
                    [](const AnimationBuilder &builder)
                    {
                      return builder.glitch();
                    })

                .race(
                    [](const AnimationBuilder &builder)
                    {
                      return builder.fadeBy(56);
                    },
                    [](const AnimationBuilder &builder)
                    {
                      return builder.any(
                                        [](const AnimationBuilder &builder)
                                        {
                                          return builder.comet(CHSV(75, 255, 255), 0.5f, 0);
                                        },
                                        [](const AnimationBuilder &builder)
                                        {
                                          return builder.comet(CHSV(160, 255, 255), -0.54f, NUM_LEDS - 1);
                                        })
                          .repeat(5);
                    })

                .clear()

                .forkJoin(
                    [](const AnimationBuilder &builder)
                    {
                      return builder.wait(5000);
                    },
                    [](const AnimationBuilder &builder)
                    {
                      return builder.rainbow();
                    })

                .clear()
                .pride()
                .build();
}

void loop()
{
  // put your main code here, to run repeatedly:
  if (program->busy)
    program->update();
  animation.apply();
}
