#pragma once
#include <iosfwd>
#include <memory>
#include <string>

// Абстрактное издание (базовый класс для PrintBook и EBook)
class Publication {
private:
    int id_;
    std::string title_;
    std::string genre_;
    int year_;
    int authorId_;

protected:
    virtual void write(std::ostream& os) const = 0;
    virtual void read(std::istream& is) = 0;

public:
    Publication(int id, std::string title, std::string genre, int year, int authorId);
    virtual ~Publication() = default;

    int getId() const { return id_; }
    const std::string& getTitle() const { return title_; }
    const std::string& getGenre() const { return genre_; }
    int getYear() const { return year_; }
    int getAuthorId() const { return authorId_; }

    void setId(int id) { id_ = id; }
    void setAuthorId(int authorId) { authorId_ = authorId; }   // id выдаёт PublishingHouse при добавлении
    void setTitle(const std::string& title);
    void setGenre(const std::string& genre);
    void setYear(int year);

    virtual double calculateCost() const = 0;       // себестоимость выпуска
    virtual int productionDays() const = 0;         // срок производства, дней
    virtual std::string typeName() const = 0;       // "PrintBook" / "EBook"

    bool operator==(const Publication& other) const { return id_ == other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Publication& p);
    friend std::istream& operator>>(std::istream& is, Publication& p);
};

using PublicationPtr = std::shared_ptr<Publication>;
