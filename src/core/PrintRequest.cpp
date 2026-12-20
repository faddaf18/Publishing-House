#include "PrintRequest.h"
#include <iomanip>
#include <istream>
#include <ostream>
#include <utility>

PrintRequest::PrintRequest(PrintRequestInit data)
    : PrintRequestState(std::move(data)) {}

int PrintRequest::progressPercent() const {
    const long long total = totalPages();
    if (total <= 0) return 0;
    long long p = printedPages_;
    if (p < 0) p = 0;
    if (p > total) p = total;
    return static_cast<int>(p * 100 / total);
}

double PrintRequest::estimate(const PrintShop& shop) const {
    return calcPrintEstimate(shop, copies_, pagesPerCopy_, binding_, priority_, extraCosts_);
}

                                                                                                
double PrintRequest::spent(const PrintShop& shop) const {
    using enum PrintStatus;
    const bool bindingStarted = status_ == Binding || status_ == Ready ||
                                status_ == Delivered;
    const bool started = printedPages_ > 0 || bindingStarted || status_ == Printing;
    double sum = 0;
    if (started) sum += shop.getSetupFee();
    sum += static_cast<double>(printedPages_) * shop.getPricePerPage();
    if (bindingStarted) sum += static_cast<double>(copies_) * bindingPricePerCopy(binding_);
    if (priority_ == PrintPriority::Urgent) sum *= 1.2;
    return sum + extraCosts_;
}

                                                                                                       
                                                 
std::ostream& operator<<(std::ostream& os, const PrintRequest& r) {
    return os << r.id_ << ' ' << r.publicationId_ << ' ' << r.shopId_ << ' ' << r.employeeId_ << ' '
              << r.copies_ << ' ' << r.pagesPerCopy_ << ' ' << static_cast<int>(r.binding_) << ' '
              << static_cast<int>(r.priority_) << ' ' << static_cast<int>(r.status_) << ' '
              << r.printedPages_ << ' ' << r.extraCosts_ << ' ' << std::quoted(r.createdDate_) << ' '
              << std::quoted(r.plannedDate_) << ' ' << std::quoted(r.note_);
}

std::istream& operator>>(std::istream& is, PrintRequest& r) {
    int id;
    int pub;
    int shop;
    int emp;
    int pages;
    int binding;
    int priority;
    int status;
    long long copies;
    long long printed;
    double extra;
    std::string created;
    std::string planned;
    std::string note;
    if (!(is >> id >> pub >> shop >> emp >> copies >> pages >> binding >> priority >> status >> printed >>
          extra >> std::quoted(created) >> std::quoted(planned) >> std::quoted(note)))
        return is;
    if (binding < 0 || binding > 3 || priority < 0 || priority > 1 || status < 0 || status > 6 ||
        copies <= 0 || pages <= 0 || printed < 0 || printed > copies * pages || extra < 0) {
        is.setstate(std::ios::failbit);
        return is;
    }
    r = PrintRequest(PrintRequestInit{id, pub, shop, emp, copies, pages,
                                      static_cast<BindingType>(binding),
                                      static_cast<PrintPriority>(priority), created, planned, note, extra});
    r.status_ = static_cast<PrintStatus>(status);
    r.printedPages_ = printed;
    return is;
}
