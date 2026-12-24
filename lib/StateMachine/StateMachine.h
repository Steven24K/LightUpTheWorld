#pragma once

#include <FastLED.h>
#include <functional>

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
    busy = false;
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
    if (!busy)
      return;

    current->update();

    if (!current->busy)
    {
      if (current == a)
        current = b;
      else
        busy = false;
    }
  }

  void reset() override
  {
    a->reset();
    b->reset();
    current = a;
    busy = true;
  }
};

struct Group : StateMachine
{
  StateMachine *a;

  Group(StateMachine *s1)
      : a(s1) {}

  void update() override
  {
    if (!busy)
      return;

    a->update();

    if (!a->busy)
      busy = false;
  }

  void reset() override
  {
    a->reset();
    busy = true;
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
    if (!busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    busy = (a->busy || b->busy);
  }

  void reset() override
  {
    a->reset();
    b->reset();
    busy = true;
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
    if (!busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    busy = (a->busy && b->busy);
  }

  void reset() override
  {
    a->reset();
    b->reset();
    busy = true;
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
    if (!busy)
      return;

    if (a->busy)
      a->update();
    if (b->busy)
      b->update();

    if (!a->busy || !b->busy)
    {
      a->busy = false;
      b->busy = false;
      busy = false;
    }
  }

  void reset() override
  {
    a->reset();
    b->reset();
    busy = true;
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
    if (!busy)
      return;

    if (sideBranch->busy)
      sideBranch->update();

    if (mainBranch->busy)
      mainBranch->update();

    if (!mainBranch->busy)
      busy = false;
  }

  void reset() override
  {
    mainBranch->reset();
    sideBranch->reset();
    busy = true;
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
      busy = false;
    }
  }

  void reset() override
  {
    current = 0;
    inner->reset();
    busy = true;
  }
};

struct RepeatUntil : StateMachine
{
  StateMachine *inner;
  std::function<bool()> predicate;

  RepeatUntil(std::function<bool()> p, StateMachine *m)
      : predicate(p), inner(m)
  {
    busy = true;
  }

  void update() override
  {
    if (!busy)
      return;

    inner->update();

    if (!inner->busy)
    {
      if (predicate())
        inner->reset();
      else
        busy = false;
    }
  }

  void reset() override
  {
    inner->reset();
    busy = true;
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
    if (!busy)
      return;

    if (!running)
    {
      start = millis();
      running = true;
    }

    if (millis() - start >= duration)
    {
      busy = false;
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
    busy = false;
  }

  void reset() override
  {
    busy = true;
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
    busy = true;
  }
};
