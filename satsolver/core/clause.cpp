#include <vector>
#include <algorithm>
#include <assert.h>
#include "clause.h"
#include "literal.h"

Clause::Clause() : m_learnt(false), m_literals(), m_watch1(), m_satisfied(false), m_watch2(), m_size(0) { }

Clause::Clause(bool learnt, std::vector<Literal> literals, Literal watch1, Literal watch2)
  : m_learnt(learnt), m_literals(literals), m_satisfied(false), m_watch1(watch1), m_watch2(watch2) { m_size = literals.size(); }

Clause::Clause(std::vector<Literal> literals)
  : m_learnt(false), m_satisfied(false), m_literals(literals), m_watch1(), m_watch2(), m_size(0) { }

Clause::Clause(Literal l) : m_watch1(l) {
  m_literals.push_back(l);
  m_size = 1;
}

int Clause::getNLiterals () const {
  return m_literals.size();
}

std::vector<Literal> Clause::getLiterals() {
  return m_literals;
}

int Clause::size () {
  return m_literals.size();
}

void Clause::addLiteral (Literal l) {
  m_literals.push_back(l);
  m_size++;
}

void Clause::clear() { m_literals.clear(); }

void Clause::removeLiteral(Literal l) {
  m_literals.erase(std::remove(m_literals.begin(), m_literals.end(), l), m_literals.end());
  m_size--;
}

bool Clause::locked()
{
  return false;
}

bool Clause::contains(Literal l)
{
  bool ret = false;
  for(Literal literal : m_literals)
    if(literal == l)
      ret = true;
  return ret;
}

bool Clause::isSatisfied() const {
  return m_satisfied;
}

void Clause::setSatisfied(bool state) {
  m_satisfied = state;
}

Literal Clause::getWatch1() {
  return m_watch1;
}

Literal Clause::getWatch2() {
  return m_watch2;
}

bool Clause::isWatch1Set() {
  return !(m_watch1 == Literal());
}

bool Clause::isWatch2Set() {
  return !(m_watch2 == Literal());
}

void Clause::setWatch1(Literal watch1) {
  m_watch1 = watch1;
}

void Clause::setWatch2(Literal watch2) {
  m_watch2 = watch2;
}

int Clause::getWatch1Pos() {
  for(int i=0; i < m_literals.size(); i++)
    if(m_literals[i] == m_watch1)
      return i;
  return -1;
}

int Clause::getWatch2Pos() {
  for(int i=0; i < m_literals.size(); i++)
    if(m_literals[i] == m_watch2)
      return i;
  return -1;
}

void Clause::switchWatch1Pos() {
  Literal temp = m_watch1;
  for(int i=0; i<m_literals.size(); i++)
    if(m_literals[i] == m_watch1)
      m_literals[i] = m_literals[0];
  m_literals[0] = temp;
}

void Clause::switchWatch2Pos() {
  Literal temp = m_watch2;
  for(int i=0; i<m_literals.size(); i++)
    if(m_literals[i] == m_watch2)
      m_literals[i] = m_literals[1];
  m_literals[1] = temp;
}


Literal& Clause::operator[] (int index)
{
  assert(index<m_literals.size());
  return m_literals[index];
}

std::ostream& operator<<(std::ostream& os, const Clause& obj) {
  int n_literals = obj.getNLiterals();
  os << "(";
  for(int i=0; i<n_literals - 1; i++)
    os << obj.m_literals[i] << ",";
  if(n_literals > 0)
    os << obj.m_literals[n_literals-1] << ")";
  else
    os<< ")";
  return os;
}

Clause Clause::operator~() {
  Clause c;
  for(Literal l : m_literals)
    c.addLiteral(~l);
  return c;
}

using iterator = std::vector<Literal>::iterator;
using const_iterator = std::vector<Literal>::const_iterator;

iterator Clause::begin()
{
  return m_literals.begin();
}

iterator Clause::end()
{
  return m_literals.end();
}

const_iterator Clause::begin() const
{
  return m_literals.cbegin();
}


const_iterator Clause::end() const
{
  return m_literals.cend();
}

