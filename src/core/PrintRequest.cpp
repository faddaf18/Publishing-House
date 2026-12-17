#include "PrintRequest.h"
#include <iomanip>
#include <istream>
#include <ostream>
#include <utility>

PrintRequest::PrintRequest(int id, int publicationId, int shopId, int employeeId, long long copies,
                           int pagesPerCopy, BindingType binding, PrintPriority priority,
                           std::string createdDate, std::string plannedDate, std::string note,
                           double extraCosts)
    : id_(id), publicationId_(publicationId), shopId_(shopId), employeeId_(employeeId), copies_(copies),
      pagesPerCopy_(pagesPerCopy), binding_(binding), priority_(priority), extraCosts_(extraCosts),
      createdDate_(std::move(createdDate)), plannedDate_(std::move(plannedDate)),
      note_(std::move(note)) {}

int PrintRequest::progressPercent() const {
    const long long total = totalPages();
    if (total <= 0) return 0;
    const long long p = printedPages_ < 0 ? 0 : (printedPages_ > total ? total : printedPages_);
    return static_cast<int>(p * 100 / total);
}

double PrintRequest::estimate(const PrintShop& shop) const {
    return calcPrintEstimate(shop, copies_, pagesPerCopy_, binding_, priority_, extraCosts_);
}

// Затрачено: приладка (когда печать началась) + напечатанные страницы + переплёт (с его начала)
double PrintRequest::spent(const PrintShop& shop) const {
    const bool bindingStarted = status_ == PrintStatus::Binding || status_ == PrintStatus::Ready ||
                                status_ == PrintStatus::Delivered;
    const bool started = printedPages_ > 0 || bindingStarted || status_ == PrintStatus::Printing;
    double sum = 0;
    if (started) sum += shop.getSetupFee();
    sum += static_cast<double>(printedPages_) * shop.getPricePerPage();
    if (bindingStarted) sum += static_cast<double>(copies_) * bindingPricePerCopy(binding_);
    if (priority_ == PrintPriority::Urgent) sum *= 1.2;
    return sum + extraCosts_;
}

// Формат: id publicationId shopId employeeId copies pagesPerCopy binding priority status printed extra
//         "создана" "плановая дата" "примечание"
std::ostream& operator<<(std::ostream& os, const PrintRequest& r) {
    return os << r.id_ << ' ' << r.publicationId_ << ' ' << r.shopId_ << ' ' << r.employeeId_ << ' '
              << r.copies_ << ' ' << r.pagesPerCopy_ << ' ' << static_cast<int>(r.binding_) << ' '
              << static_cast<int>(r.priority_) << ' ' << static_cast<int>(r.status_) << ' '
              << r.printedPages_ << ' ' << r.extraCosts_ << ' ' << std::quoted(r.createdDate_) << ' '
              << std::quoted(r.plannedDate_) << ' ' << std::quoted(r.note_);
}

std::istream& operator>>(std::istream& is, PrintRequest& r) {
    int id, pub, shop, emp, pages, binding, priority, status;
    long long copies, printed;
    double extra;
    std::string created, planned, note;
    if (!(is >> id >> pub >> shop >> emp >> copies >> pages >> binding >> priority >> status >> printed >>
          extra >> std::quoted(created) >> std::quoted(planned) >> std::quoted(note)))
        return is;
    if (binding < 0 || binding > 3 || priority < 0 || priority > 1 || status < 0 || status > 6 ||
        copies <= 0 || pages <= 0 || printed < 0 || printed > copies * pages || extra < 0) {
        is.setstate(std::ios::failbit);
        return is;
    }
    r = PrintRequest(id, pub, shop, emp, copies, pages, static_cast<BindingType>(binding),
                     static_cast<PrintPriority>(priority), created, planned, note, extra);
    r.status_ = static_cast<PrintStatus>(status);
    r.printedPages_ = printed;
    return is;
}
