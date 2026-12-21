#include "core/headers/PrintRequest.h"
#include <iomanip>
#include <istream>
#include <ostream>
#include <utility>
#include "core/headers/EnumUtils.h"

PrintRequest::PrintRequest(PrintRequestInit data)
    : PrintRequestState(std::move(data)) {}

int PrintRequest::progressPercent() const {
    const long long total = totalPages();
    if (total <= 0) return 0;
    long long p = getPrintedPages();
    if (p < 0) p = 0;
    if (p > total) p = total;
    return static_cast<int>(p * 100 / total);
}

double PrintRequest::estimate(const PrintShop& shop) const {
    return calcPrintEstimate(shop, getCopies(), getPagesPerCopy(), getBinding(), getPriority(), getExtraCosts());
}

                                                                                                
double PrintRequest::spent(const PrintShop& shop) const {
    using enum PrintStatus;
    const PrintStatus current = getStatus();
    const bool bindingStarted = current == Binding || current == Ready || current == Delivered;
    const bool started = getPrintedPages() > 0 || bindingStarted || current == Printing;
    double sum = 0;
    if (started) sum += shop.getSetupFee();
    sum += static_cast<double>(getPrintedPages()) * shop.getPricePerPage();
    if (bindingStarted) sum += static_cast<double>(getCopies()) * bindingPricePerCopy(getBinding());
    if (getPriority() == PrintPriority::Urgent) sum *= 1.2;
    return sum + getExtraCosts();
}

                                                                                                       
                                                 
std::ostream& PrintRequest::writeRecord(std::ostream& os, const PrintRequest& r) {
    return os << r.getId() << ' ' << r.getPublicationId() << ' ' << r.getShopId() << ' ' << r.getEmployeeId() << ' '
              << r.getCopies() << ' ' << r.getPagesPerCopy() << ' ' << util::toUnderlying(r.getBinding()) << ' '
              << util::toUnderlying(r.getPriority()) << ' ' << util::toUnderlying(r.getStatus()) << ' '
              << r.getPrintedPages() << ' ' << r.getExtraCosts() << ' ' << std::quoted(r.getCreatedDate()) << ' '
              << std::quoted(r.getPlannedDate()) << ' ' << std::quoted(r.getNote());
}

std::istream& PrintRequest::readRecord(std::istream& is, PrintRequest& r) {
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
    r.setStatus(static_cast<PrintStatus>(status));
    r.setPrintedPages(printed);
    return is;
}
