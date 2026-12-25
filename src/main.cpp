#include <FastLED.h>
#include <StateMachine.h>

#define LED_PIN 2
#define NUM_LEDS 59

#define WIDTH 29
#define HEIGHT 2

CRGB LED_ARRAY[NUM_LEDS];
int BRIGHTNESS = 100;

struct LightBuilder
{
  StateMachine *machine;

  LightBuilder(StateMachine *m = new IdentityMachine())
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

  LightBuilder then(StateMachine *next) const
  {
    return LightBuilder(new Then(machine, next));
  }

  LightBuilder group(std::function<LightBuilder(const LightBuilder &)> b) const
  {
    auto m = b(LightBuilder()).build();
    return then(new Group(m));
  }

  LightBuilder any(std::function<LightBuilder(const LightBuilder &)> b1, std::function<LightBuilder(const LightBuilder &)> b2) const
  {
    auto m1 = b1(LightBuilder()).build();
    auto m2 = b2(LightBuilder()).build();
    return then(new Any(m1, m2));
  }

  LightBuilder all(std::function<LightBuilder(const LightBuilder &)> b1, std::function<LightBuilder(const LightBuilder &)> b2) const
  {
    auto m1 = b1(LightBuilder()).build();
    auto m2 = b2(LightBuilder()).build();
    return then(new All(m1, m2));
  }

  LightBuilder race(std::function<LightBuilder(const LightBuilder &)> b1, std::function<LightBuilder(const LightBuilder &)> b2) const
  {
    auto m1 = b1(LightBuilder()).build();
    auto m2 = b2(LightBuilder()).build();
    return then(new Race(m1, m2));
  }

  LightBuilder forkJoin(
      std::function<LightBuilder(const LightBuilder &)> mainFn,
      std::function<LightBuilder(const LightBuilder &)> sideFn) const
  {
    auto mainB = mainFn(LightBuilder()).build();
    auto sideB = sideFn(LightBuilder()).build();
    return then(new ForkJoin(mainB, sideB));
  }

  LightBuilder call(std::function<void()> fn) const
  {
    return then(new Call(fn));
  }

  LightBuilder callIf(
      std::function<bool()> pred,
      std::function<void()> fn) const
  {
    return then(new Call([pred, fn]()
                         {
      if (pred()) fn(); }));
  }

  LightBuilder effect(std::function<void()> fn) const
  {
    return then(new Effect(fn));
  }

  LightBuilder wait(unsigned long ms) const
  {
    return then(new Wait(ms));
  }

  LightBuilder repeat(int n) const
  {
    return then(new Repeat(n, machine));
  }

  LightBuilder repeat(std::function<LightBuilder(const LightBuilder &, const int &)> f, int n) const
  {
    LightBuilder result = LightBuilder();
    int i = 0;
    while (i < n)
    {
      auto action = f(result.machine, i).build();
      result = result.then(action);
      i++;
    }
    return then(result.machine);
  }

  LightBuilder repeatUntil(std::function<bool()> p) const
  {
    return then(new RepeatUntil(p, machine));
  }

  LightBuilder setBrightness(int b) const
  {
    return call([this, b]()
                { BRIGHTNESS = b; });
  }

  LightBuilder setPixel(int pos, CRGB color) const
  {
    return call([this, pos, color]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = color; });
  }

  LightBuilder slice(CRGB color, int start, int end) const
  {
    return call([this, color, start, end]()
                {
      if (start >= 0 && end <= NUM_LEDS && start < end) {
        for (int i = start; i < end; i++) {
          LED_ARRAY[i] = color;
        }
      } });
  }

  LightBuilder unsetPixel(int pos) const
  {
    return call([this, pos]()
                {
      if (pos >= 0 && pos < NUM_LEDS)
        LED_ARRAY[pos] = CRGB::Black; });
  }

  LightBuilder clear() const
  {
    return call([this]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, CRGB::Black); });
  }

  LightBuilder fill(CRGB color) const
  {
    return call([this, color]()
                { fl::fill_solid(LED_ARRAY, NUM_LEDS, color); });
  }

  LightBuilder fadeBy(uint8_t amount) const
  {
    return call([this, amount]()
                { fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, amount); });
  }

  LightBuilder glitch(CRGB colors[6]) const
  {
    return call([this, colors]()
                {
                  int idx = random16(NUM_LEDS);
                  int colorIdx = random16(0, 6);
                  LED_ARRAY[idx] = colors[colorIdx]; });
  }

  LightBuilder rainbow() const
  {
    return effect([this]()
                  { fl::fill_rainbow(LED_ARRAY, NUM_LEDS, 0, 7); });
  }

  LightBuilder pride() const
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

  LightBuilder juggle() const
  {
    return any(
        [](const LightBuilder &builder)
        {
          return builder.fadeBy(55);
        },
        [](const LightBuilder &builder)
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

  LightBuilder sliceJuggle(int start, int end) const
  {
    return any(
        [](const LightBuilder &builder)
        {
          return builder.fadeBy(55);
        },
        [start, end](const LightBuilder &builder)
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

  LightBuilder rainbowGlitter() const
  {
    return any(
        [](const LightBuilder &builder)
        {
          return builder.rainbow();
        },
        [](const LightBuilder &builder)
        {
          return builder.addGlitter(80, CRGB::White);
        });
  }

  LightBuilder addGlitter(fract8 chanceOfGlitter, CRGB color) const
  {
    return effect([chanceOfGlitter, color]()
                  {
                    if (random8() < chanceOfGlitter)
                    {
                      LED_ARRAY[random16(NUM_LEDS)] += color;
                    } });
  }

  LightBuilder confetti() const
  {
    return effect([]()
                  {
                    static uint8_t gHue = 0;
                    fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, 10);
                    int pos = random16(NUM_LEDS);
                    LED_ARRAY[pos] += CHSV(gHue + random8(64), 200, 255);
                    gHue++; });
  }

  LightBuilder sinelon() const
  {
    return effect([]()
                  {
                    static uint8_t gHue = 0;
                    fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, 20);
                    int pos = beatsin16(13, 0, NUM_LEDS - 1);
                    LED_ARRAY[pos] += CHSV(gHue, 255, 192);
                    gHue++; });
  }

  LightBuilder bpm(int bpm) const
  {
    return effect([this, bpm]()
                  {
                    int gHue = 0;
                    uint8_t BeatsPerMinute = bpm;
                    CRGBPalette16 palette = PartyColors_p;
                    uint8_t beat = beatsin8(BeatsPerMinute, 64, 255);
                    for (int i = 0; i < NUM_LEDS; i++) {  //9948
                      LED_ARRAY[i] = ColorFromPalette(palette, gHue + (i * 2), beat - gHue + (i * 10));
                    } });
  }

  LightBuilder shower() const
  {
    return effect([]()
                  {
                    static uint8_t gHue = 0;
                    for (int i = 0; i < NUM_LEDS; i++) {
                      LED_ARRAY[i] = CHSV(gHue, 255, 255);
                      gHue += 8;
                    } });
  }

  LightBuilder fire(CRGB color, int size, int trail, bool random) const
  {
    return effect([this, color, size, trail, random]()
                  {
                    fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, trail);
                    for (int j = 0; j < size; j++) {
                      if ((j < NUM_LEDS) && (j >= 0)) {
                        LED_ARRAY[j] = color;
                      }
                    }
                    if (random) {
                      for (int j = 0; j < NUM_LEDS; j++) {
                        if ((random8() < 128)) {
                          LED_ARRAY[j].fadeToBlackBy(trail);
                        }
                      }
                    } });
  }

  LightBuilder calm_wave(CRGB color, int startPos, int tailLength, int speed) const
  {
    return effect([this, color, startPos, tailLength, speed]()
                  {
                    static int pos = startPos;
                    fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, 50);
                    for (int j = 0; j < tailLength; j++) {
                      if ((pos - j < NUM_LEDS) && (pos - j >= 0)) {
                        LED_ARRAY[pos - j] = color;
                      }
                    }
                    pos += speed;
                    if (pos >= NUM_LEDS + tailLength) {
                      pos = -tailLength;
                    } });
  }

  LightBuilder commet(CRGB color, int startPos, int tailLength, int speed) const
  {
    return effect([this, color, startPos, tailLength, speed]()
                  {
                    static int pos = startPos;
                    fl::fadeToBlackBy(LED_ARRAY, NUM_LEDS, 50);
                    for (int j = 0; j < tailLength; j++) {
                      if ((pos - j < NUM_LEDS) && (pos - j >= 0)) {
                        LED_ARRAY[pos - j] = color;
                      }
                    }
                    pos += speed;
                    if (pos >= NUM_LEDS + tailLength) {
                      pos = -tailLength;
                    } });
  }

  LightBuilder draw_line_h(int y, CRGB color) const
  {
    return call([this, y, color]()
                {
                    for (int x = 0; x < WIDTH; x++) {
                      int idx = get_index(x, y);
                      LED_ARRAY[idx] = color;
                    } });
  }

  LightBuilder draw_line_v(int x, CRGB color) const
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
    FastLED.delay(100);
  }
};

LightBuilder shine_a_light;
StateMachine *the_light;

void setup()
{
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(LED_ARRAY, NUM_LEDS);

  the_light = shine_a_light
                  .race(
                      [](const LightBuilder &on_fire)
                      {
                        return on_fire.all(
                            [](const LightBuilder &fuel)
                            {
                              return fuel.fire(CRGB::DarkRed, 59, 20, true);
                            },
                            [](const LightBuilder &spark)
                            {
                              return spark.addGlitter(50, CRGB::Gold);
                            });
                      },
                      [](const LightBuilder &cooler)
                      {
                        return cooler
                            .wait(1000)
                            .repeat([](const LightBuilder &keep_going, const int &i)
                                    { 
                                    CRGB colors[6] = {CRGB::Blue, CRGB::DeepSkyBlue, CRGB::LawnGreen, CRGB::Aqua, CRGB::ForestGreen, CRGB::Purple};
                                    return keep_going.glitch(colors).wait(300); }, 100)
                            .wait(1000)
                            .fadeBy(50);
                      })

                  .calm_wave(CRGB::LightBlue, 0, 10, 1)
                  
                  .build();
}

void loop()
{
  if (the_light->busy)
  {
    the_light->update();
  }
  shine_a_light.apply();
}
