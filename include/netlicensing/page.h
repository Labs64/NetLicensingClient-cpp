#ifndef __PAGE_H__
#define __PAGE_H__

#include <list>
#include <string>

namespace netlicensing {

/**
 * @brief Paging information of a list response.
 *
 * Ask for a page with the filter of a list call, for example "page=0;items=50". Pages start at 0;
 * NetLicensing returns at most 100 items per page.
 */
class PageInfo {
  int pageNumber_i = 0;
  int itemsNumber_i = 0;
  int totalPages_i = 0;
  int totalItems_i = 0;
  bool hasNext_i = false;

 public:
  PageInfo() {}
  PageInfo(int pageNumber, int itemsNumber, int totalPages, int totalItems, bool hasNext)
    : pageNumber_i(pageNumber), itemsNumber_i(itemsNumber), totalPages_i(totalPages),
      totalItems_i(totalItems), hasNext_i(hasNext) {}

  /** Index of this page, starting at 0. */
  int getPageNumber() const { return pageNumber_i; }
  /** Number of items on this page. */
  int getItemsNumber() const { return itemsNumber_i; }
  /** Number of pages. */
  int getTotalPages() const { return totalPages_i; }
  /** Number of items on all pages. */
  int getTotalItems() const { return totalItems_i; }
  /** True if there is a page after this one. */
  bool hasNext() const { return hasNext_i; }
};

/**
 * @brief One page of a list result: the items, plus the paging information.
 *
 * A Page is a std::list, so code that stores list results in a std::list keeps working.
 */
template<typename T>
class Page : public std::list<T>, public PageInfo {
 public:
  Page() {}
  Page(const std::list<T>& items, const PageInfo& info) : std::list<T>(items), PageInfo(info) {}
};

}  // namespace netlicensing

#endif  // __PAGE_H__
