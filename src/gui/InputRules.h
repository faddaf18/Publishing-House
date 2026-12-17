#pragma once
// Правила ввода для полей: недопустимые символы просто не набираются с клавиатуры
// (и не вставляются из буфера). Итоговая проверка выполняется при нажатии «ОК».
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QString>
#include "core/Utils.h"

namespace InputRules {

inline void applyPattern(QLineEdit* edit, const char* pattern, int maxLength) {
    edit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QString::fromUtf8(pattern)), edit));
    edit->setMaxLength(maxLength);
}

// Фамилия, имя, отчество, жанр: русские и латинские буквы, пробел, дефис, апостроф
inline void nameField(QLineEdit* edit, int maxLength = 40) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё\-' ]*)re", maxLength);
}

// Название издания: буквы, цифры, пробел и основные знаки препинания
inline void titleField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё0-9 .,:;!?'"«»()+#&/–—\-]*)re", 150);
}

inline void emailField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-z0-9._%+@\-]*)re", 50);
}

inline void phoneField(QLineEdit* edit) {
    applyPattern(edit, R"re([0-9+()\- ]*)re", 20);
}

// Email и телефон проверяет ядро (util), чтобы правила были едиными
inline bool isValidEmail(const QString& s) { return util::isValidEmail(s.toStdString()); }

// Телефон принимается в любом привычном виде (+375291234567, 80291234567, 29 123-45-67),
// а хранится и показывается всегда как «+375 29 123-45-67»
inline bool isValidPhone(const QString& s) { return util::isValidPhone(s.toStdString()); }

inline void loginField(QLineEdit* edit) { applyPattern(edit, R"re([\p{L}\p{N}._\-]*)re", 30); }

// В названии должна быть хотя бы одна буква или цифра
inline bool isValidTitle(const QString& s) {
    for (QChar c : s)
        if (c.isLetterOrNumber()) return true;
    return false;
}

} // namespace InputRules
