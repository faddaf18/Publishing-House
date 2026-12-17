#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>
#include "PrintShop.h"

                
enum class BindingType { Perfect, Hardcover, Sewn, Spiral };
                                                                                                       
                                        
enum class PrintStatus { New, Approved, Printing, Binding, Ready, Delivered, Cancelled };
enum class PrintPriority { Normal, Urgent };

inline const char* toString(BindingType b) {
    switch (b) {
        case BindingType::Perfect:   return "Мягкий (клеевое скрепление)";
        case BindingType::Hardcover: return "Твёрдый (7БЦ)";
        case BindingType::Sewn:      return "Нитяное шитьё";
        case BindingType::Spiral:    return "Пружина";
    }
    return "?";
}

                                             
inline double bindingPricePerCopy(BindingType b) {
    switch (b) {
        case BindingType::Perfect:   return 0.80;
        case BindingType::Hardcover: return 3.50;
        case BindingType::Sewn:      return 2.00;
        case BindingType::Spiral:    return 1.20;
    }
    return 0;
}

inline const char* toString(PrintStatus s) {
    switch (s) {
        case PrintStatus::New:       return "Заявка создана";
        case PrintStatus::Approved:  return "Согласована";
        case PrintStatus::Printing:  return "Печатается";
        case PrintStatus::Binding:   return "Переплёт";
        case PrintStatus::Ready:     return "Готова к выдаче";
        case PrintStatus::Delivered: return "Выдана";
        case PrintStatus::Cancelled: return "Отменена";
    }
    return "?";
}

inline const char* toString(PrintPriority p) {
    return p == PrintPriority::Urgent ? "Срочная" : "Обычная";
}

                                           
inline std::vector<PrintStatus> allowedNext(PrintStatus s) {
    switch (s) {
        case PrintStatus::New:      return {PrintStatus::Approved, PrintStatus::Cancelled};
        case PrintStatus::Approved: return {PrintStatus::Printing, PrintStatus::Cancelled};
        case PrintStatus::Printing: return {PrintStatus::Binding, PrintStatus::Cancelled};
        case PrintStatus::Binding:  return {PrintStatus::Ready, PrintStatus::Cancelled};
        case PrintStatus::Ready:    return {PrintStatus::Delivered};
        default:                    return {};
    }
}

                                                                                                    
inline double calcPrintEstimate(const PrintShop& shop, long long copies, int pagesPerCopy, BindingType binding,
                                PrintPriority priority, double extraCosts) {
    double sum = shop.getSetupFee() +
                 static_cast<double>(copies) * (pagesPerCopy * shop.getPricePerPage() + bindingPricePerCopy(binding));
    if (priority == PrintPriority::Urgent) sum *= 1.2;
    return sum + extraCosts;
}

                                                                                        
inline int calcPrintDays(long long copies, BindingType binding, PrintPriority priority) {
    int days = 7 + static_cast<int>(copies / 1000);
    switch (binding) {
        case BindingType::Perfect:   days += 1; break;
        case BindingType::Hardcover: days += 4; break;
        case BindingType::Sewn:      days += 3; break;
        case BindingType::Spiral:    break;
    }
    if (priority == PrintPriority::Urgent) days = days * 6 / 10;
    return days < 3 ? 3 : days;
}

                                                                                      
                                                                                                   
struct PrintEvent {
    std::string date;                  
    PrintStatus status;                                 
    int employeeId;                                  
    std::string note;
    PrintStatus prevStatus = PrintStatus::New;
    long long prevPrinted = -1;
    double prevExtra = 0;
};

class PrintRequest {
    int id_ = 0, publicationId_ = 0, shopId_ = 0, employeeId_ = 0;
    long long copies_ = 0;
    int pagesPerCopy_ = 0;
    BindingType binding_ = BindingType::Perfect;
    PrintPriority priority_ = PrintPriority::Normal;
    PrintStatus status_ = PrintStatus::New;
    long long printedPages_ = 0;
    double extraCosts_ = 0;
    std::string createdDate_, plannedDate_, note_;
    std::vector<PrintEvent> history_;
public:
    PrintRequest() = default;
    PrintRequest(int id, int publicationId, int shopId, int employeeId, long long copies, int pagesPerCopy,
                 BindingType binding, PrintPriority priority, std::string createdDate,
                 std::string plannedDate, std::string note, double extraCosts);

    int getId() const { return id_; }
    int getPublicationId() const { return publicationId_; }
    int getShopId() const { return shopId_; }
    int getEmployeeId() const { return employeeId_; }                          
    long long getCopies() const { return copies_; }
    int getPagesPerCopy() const { return pagesPerCopy_; }
    BindingType getBinding() const { return binding_; }
    PrintPriority getPriority() const { return priority_; }
    PrintStatus getStatus() const { return status_; }
    long long getPrintedPages() const { return printedPages_; }
    double getExtraCosts() const { return extraCosts_; }
    const std::string& getCreatedDate() const { return createdDate_; }
    const std::string& getPlannedDate() const { return plannedDate_; }
    const std::string& getNote() const { return note_; }
    const std::vector<PrintEvent>& getHistory() const { return history_; }

    void setPublicationId(int v) { publicationId_ = v; }
    void setPagesPerCopy(int v) { pagesPerCopy_ = v; }
    void setCreatorId(int v) { employeeId_ = v; }
    void setCreatedDate(const std::string& v) { createdDate_ = v; }
    void setShopId(int v) { shopId_ = v; }
    void setCopies(long long v) { copies_ = v; }
    void setBinding(BindingType v) { binding_ = v; }
    void setPriority(PrintPriority v) { priority_ = v; }
    void setStatus(PrintStatus v) { status_ = v; }
    void setPrintedPages(long long v) { printedPages_ = v; }
    void setExtraCosts(double v) { extraCosts_ = v; }
    void setPlannedDate(const std::string& v) { plannedDate_ = v; }
    void setNote(const std::string& v) { note_ = v; }
    void addEvent(PrintEvent e) { history_.push_back(std::move(e)); }

                                                                                                           
                                                        
    bool canUndo() const { return history_.size() >= 2 && history_.back().prevPrinted >= 0; }
    PrintEvent undoLast() {
        PrintEvent e = history_.back();
        history_.pop_back();
        status_ = e.prevStatus;
        printedPages_ = e.prevPrinted;
        extraCosts_ = e.prevExtra;
        return e;
    }

    long long totalPages() const { return copies_ * pagesPerCopy_; }                          
    int progressPercent() const;                                           
    bool isFinal() const { return status_ == PrintStatus::Delivered || status_ == PrintStatus::Cancelled; }
    bool isActive() const {                                          
        return status_ == PrintStatus::New || status_ == PrintStatus::Approved ||
               status_ == PrintStatus::Printing || status_ == PrintStatus::Binding;
    }

    double estimate(const PrintShop& shop) const;                  
    double spent(const PrintShop& shop) const;                              

    bool operator==(const PrintRequest& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const PrintRequest& r);
    friend std::istream& operator>>(std::istream& is, PrintRequest& r);
};

using PrintRequestPtr = std::shared_ptr<PrintRequest>;

                                                                                      
struct PrintRequestData {
    int publicationId = 0;
    int shopId = 0;
    long long copies = 1;
    BindingType binding = BindingType::Perfect;
    PrintPriority priority = PrintPriority::Normal;
    PrintStatus status = PrintStatus::New;
    long long printedPages = 0;
    double extraCosts = 0;
    std::string createdDate, plannedDate;
    int creatorId = 0;
    std::string note;
};
