#include <algorithm>

template<typename A>
bool inHeap(std::vector<A> heap, A x)
{
  if(std::find(heap.begin(), heap.end(), x) != heap.end())
    return true;
  else
    return false;
}

template<typename A, typename B>
void reorderHeap(std::vector<A>& order_heap, B comp) {
  std::make_heap(order_heap.begin(), order_heap.end(), comp);
}

template<typename A, typename B>
void reorderQueue(std::priority_queue<A, std::vector<A>, B>& pQueue, B comp) {
  std::make_heap(const_cast<A*>(&pQueue.top()),
                 const_cast<A*>(&pQueue.top()) + pQueue.size(),
                 comp);

}

template<typename A, typename B>
bool inQueue(std::priority_queue<A, std::vector<A>, B> queue, A x) {
  while(queue.size() > 0) {
    Literal elem = queue.top();
    queue.pop();
    if(elem == x)
      return true;
  }
  return false;
}
