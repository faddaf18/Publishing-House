#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "core/headers/PrintShop.h"

                
enum class BindingType { Perfect, Hardcover, Sewn, Spiral };
                                                                                                       
                                        
enum class PrintStatus { New, Approved, Printing, Binding, Ready, Delivered, Cancelled };
enum class PrintPriority { Normal, Urgent };

inline const char* toString(BindingType b) {
    using enum BindingType;
    switch (b) {
        case Perfect:   return "Мягкий (клеевое скрепление)";
        case Hardcover: return "Твёрдый (7БЦ)";
        case Sewn:      return "Нитяное шитьё";
        case Spiral:    return "Пружина";
    }
    return "?";
}

                                             
inline double bindingPricePerCopy(BindingType b) {
    using enum BindingType;
    switch (b) {
        case Perfect:   return 0.80;
        case Hardcover: return 3.50;
        case Sewn:      return 2.00;
        case Spiral:    return 1.20;
    }
    return 0;
}

inline const char* toString(PrintStatus s) {
    using enum PrintStatus;
    switch (s) {
        case New:       return "Заявка создана";
        case Approved:  return "Согласована";
        case Printing:  return "Печатается";
        case Binding:   return "Переплёт";
        case Ready:     return "Готова к выдаче";
        case Delivered: return "Выдана";
        case Cancelled: return "Отменена";
    }
    return "?";
}

inline const char* toString(PrintPriority p) {
    return p == PrintPriority::Urgent ? "Срочная" : "Обычная";
}

                                           
inline std::vector<PrintStatus> allowedNext(PrintStatus s) {
    using enum PrintStatus;
    switch (s) {
        case New:      return {Approved, Cancelled};
        case Approved: return {Printing, Cancelled};
        case Printing: return {Binding, Cancelled};
        case Binding:  return {Ready, Cancelled};
        case Ready:    return {Delivered};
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
    using enum BindingType;
    int days = 7 + static_cast<int>(copies / 1000);
    switch (binding) {
        case Perfect:   days += 1; break;
        case Hardcover: days += 4; break;
        case Sewn:      days += 3; break;
        case Spiral:    break;
    }
    if (priority == PrintPriority::Urgent) days = days * 6 / 10;
    return days < 3 ? 3 : days;
}

                                                                                      
                                                                                                   
struct PrintRequestInit {
    int id = 0;
    int publicationId = 0;
    int shopId = 0;
    int employeeId = 0;
    long long copies = 0;
    int pagesPerCopy = 0;
    BindingType binding = BindingType::Perfect;
    PrintPriority priority = PrintPriority::Normal;
    std::string createdDate;
    std::string plannedDate;
    std::string note;
    double extraCosts = 0;
};

struct PrintEvent {
    std::string date;                  
    PrintStatus status;                                 
    int employeeId;                                  
    std::string note;
    PrintStatus prevStatus = PrintStatus::New;
    long long prevPrinted = -1;
    double prevExtra = 0;
};

class PrintRequest;

class PrintRequestState {
private:
    int id_ = 0;
    int publicationId_ = 0;
    int shopId_ = 0;
    int employeeId_ = 0;
    long long copies_ = 0;
    int pagesPerCopy_ = 0;
    BindingType binding_ = BindingType::Perfect;
    PrintPriority priority_ = PrintPriority::Normal;
    PrintStatus status_ = PrintStatus::New;
    long long printedPages_ = 0;
    double extraCosts_ = 0;
    std::string createdDate_;
    std::string plannedDate_;
    std::string note_;

public:
    explicit PrintRequestState(PrintRequestInit data)
        : id_(data.id), publicationId_(data.publicationId), shopId_(data.shopId),
          employeeId_(data.employeeId), copies_(data.copies), pagesPerCopy_(data.pagesPerCopy),
          binding_(data.binding), priority_(data.priority), extraCosts_(data.extraCosts),
          createdDate_(std::move(data.createdDate)), plannedDate_(std::move(data.plannedDate)),
          note_(std::move(data.note)) {}

    PrintRequestState() = default;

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

    void setPublicationId(int value) { publicationId_ = value; }
    void setPagesPerCopy(int value) { pagesPerCopy_ = value; }
    void setCreatorId(int value) { employeeId_ = value; }
    void setCreatedDate(std::string_view value) { createdDate_.assign(value); }
    void setShopId(int value) { shopId_ = value; }
    void setCopies(long long value) { copies_ = value; }
    void setBinding(BindingType value) { binding_ = value; }
    void setPriority(PrintPriority value) { priority_ = value; }
    void setStatus(PrintStatus value) { status_ = value; }
    void setPrintedPages(long long value) { printedPages_ = value; }
    void setExtraCosts(double value) { extraCosts_ = value; }
    void setPlannedDate(std::string_view value) { plannedDate_.assign(value); }
    void setNote(std::string_view value) { note_.assign(value); }
};

class PrintRequest : public PrintRequestState {
    std::vector<PrintEvent> history_;

public:
    PrintRequest() = default;
    explicit PrintRequest(PrintRequestInit data);

    const std::vector<PrintEvent>& getHistory() const { return history_; }
    void addEvent(PrintEvent event) { history_.push_back(std::move(event)); }

    bool canUndo() const { return history_.size() >= 2 && history_.back().prevPrinted >= 0; }
    PrintEvent undoLast() {
        PrintEvent event = history_.back();
        history_.pop_back();
        setStatus(event.prevStatus);
        setPrintedPages(event.prevPrinted);
        setExtraCosts(event.prevExtra);
        return event;
    }

    long long totalPages() const { return getCopies() * getPagesPerCopy(); }
    int progressPercent() const;
    bool isFinal() const { return getStatus() == PrintStatus::Delivered || getStatus() == PrintStatus::Cancelled; }
    bool isActive() const {
        using enum PrintStatus;
        const PrintStatus current = getStatus();
        return current == New || current == Approved || current == Printing || current == Binding;
    }

    double estimate(const PrintShop& shop) const;
    double spent(const PrintShop& shop) const;

    friend bool operator==(const PrintRequest& left, const PrintRequest& right) {
        return left.getId() == right.getId();
    }

    friend std::ostream& operator<<(std::ostream& os, const PrintRequest& request) {
        return PrintRequest::writeRecord(os, request);
    }
    friend std::istream& operator>>(std::istream& is, PrintRequest& request) {
        return PrintRequest::readRecord(is, request);
    }

private:
    static std::ostream& writeRecord(std::ostream& os, const PrintRequest& request);
    static std::istream& readRecord(std::istream& is, PrintRequest& request);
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
    std::string createdDate;
    std::string plannedDate;
    int creatorId = 0;
    std::string note;
};
