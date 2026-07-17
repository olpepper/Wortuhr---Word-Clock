#include "core/ClockPhrase.h"

namespace wortuhr {

namespace {

uint8_t normalizeHour(uint8_t hour) {
  const uint8_t normalized = hour % 12;
  return normalized == 0 ? 12 : normalized;
}

uint8_t nextHour(uint8_t hour) {
  return hour == 12 ? 1 : hour + 1;
}

void addHour(ClockPhrase &phrase, uint8_t hour, bool exact) {
  switch (hour) {
    case 1:
      phrase.add(exact ? WordId::OneExact : WordId::One);
      break;
    case 2:
      phrase.add(WordId::Two);
      break;
    case 3:
      phrase.add(WordId::Three);
      break;
    case 4:
      phrase.add(WordId::Four);
      break;
    case 5:
      phrase.add(WordId::Five);
      break;
    case 6:
      phrase.add(WordId::Six);
      break;
    case 7:
      phrase.add(WordId::Seven);
      break;
    case 8:
      phrase.add(WordId::Eight);
      break;
    case 9:
      phrase.add(WordId::Nine);
      break;
    case 10:
      phrase.add(WordId::Ten);
      break;
    case 11:
      phrase.add(WordId::Eleven);
      break;
    default:
      phrase.add(WordId::Twelve);
      break;
  }
}

}  // namespace

bool ClockPhrase::contains(WordId word) const {
  return (words & (1UL << static_cast<uint8_t>(word))) != 0;
}

void ClockPhrase::add(WordId word) {
  words |= 1UL << static_cast<uint8_t>(word);
}

ClockPhrase buildClockPhrase(uint8_t hour, uint8_t minute, Dialect dialect) {
  ClockPhrase phrase;
  phrase.add(WordId::Es);
  phrase.add(WordId::Ist);
  phrase.minuteDots = minute % 5;

  const uint8_t roundedMinute = (minute / 5) * 5;
  const uint8_t currentHour = normalizeHour(hour);
  const uint8_t followingHour = nextHour(currentHour);

  switch (roundedMinute) {
    case 0:
      addHour(phrase, currentHour, true);
      phrase.add(WordId::Clock);
      break;
    case 5:
      phrase.add(WordId::MinuteFive);
      phrase.add(WordId::After);
      addHour(phrase, currentHour, false);
      break;
    case 10:
      phrase.add(WordId::MinuteTen);
      phrase.add(WordId::After);
      addHour(phrase, currentHour, false);
      break;
    case 15:
      phrase.add(WordId::Quarter);
      if (dialect == Dialect::West) {
        phrase.add(WordId::After);
        addHour(phrase, currentHour, false);
      } else {
        addHour(phrase, followingHour, false);
      }
      break;
    case 20:
      phrase.add(WordId::Twenty);
      phrase.add(WordId::After);
      addHour(phrase, currentHour, false);
      break;
    case 25:
      phrase.add(WordId::MinuteFive);
      phrase.add(WordId::Before);
      phrase.add(WordId::Half);
      addHour(phrase, followingHour, false);
      break;
    case 30:
      phrase.add(WordId::Half);
      addHour(phrase, followingHour, false);
      break;
    case 35:
      phrase.add(WordId::MinuteFive);
      phrase.add(WordId::After);
      phrase.add(WordId::Half);
      addHour(phrase, followingHour, false);
      break;
    case 40:
      phrase.add(WordId::Twenty);
      phrase.add(WordId::Before);
      addHour(phrase, followingHour, false);
      break;
    case 45:
      if (dialect == Dialect::West) {
        phrase.add(WordId::Quarter);
        phrase.add(WordId::Before);
      } else {
        phrase.add(WordId::ThreeQuarter);
      }
      addHour(phrase, followingHour, false);
      break;
    case 50:
      phrase.add(WordId::MinuteTen);
      phrase.add(WordId::Before);
      addHour(phrase, followingHour, false);
      break;
    default:
      phrase.add(WordId::MinuteFive);
      phrase.add(WordId::Before);
      addHour(phrase, followingHour, false);
      break;
  }

  return phrase;
}

}  // namespace wortuhr

