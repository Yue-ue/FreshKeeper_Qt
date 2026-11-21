#include "family_food_safety.h"

#include <QRegularExpression>

namespace {
bool containsTerm(const QString &text, const QString &term) {
    return !term.isEmpty() && text.contains(term, Qt::CaseInsensitive);
}

}

QStringList FamilyFoodSafety::preferenceTerms(const QString &text) {
    QStringList terms;
    for (const QString &raw : text.split(QRegularExpression(QStringLiteral("[,，、;；\\s]+")), Qt::SkipEmptyParts)) {
        const QString term = raw.trimmed();
        if (!term.isEmpty() && term != QStringLiteral("无") && term.compare(QStringLiteral("没有"), Qt::CaseInsensitive) != 0)
            terms.append(term);
    }
    return terms;
}

bool FamilyFoodSafety::conflicts(const FamilyPreference &member, const QString &dishName,
                                 const QString &description, const QString &steps,
                                 const QStringList &ingredients, QString *reason) {
    const QStringList texts = {dishName, description, steps};
    for (const auto &entry : {qMakePair(QStringLiteral("过敏"), preferenceTerms(member.allergies)),
                              qMakePair(QStringLiteral("忌口"), preferenceTerms(member.dislikes))}) {
        for (const QString &term : entry.second) {
            bool matched = false;
            for (const QString &text : texts) matched = matched || containsTerm(text, term);
            for (const QString &ingredient : ingredients) matched = matched || containsTerm(ingredient, term);
            if (matched) {
                if (reason) *reason = QStringLiteral("%1：%2（%3）").arg(entry.first, term, member.memberName);
                return true;
            }
        }
    }
    return false;
}

QString FamilyFoodSafety::conflictForHousehold(const QList<FamilyPreference> &members,
                                                const QString &dishName, const QString &description,
                                                const QString &steps, const QStringList &ingredients,
                                                bool includeDislikes) {
    for (const auto &member : members) {
        const QStringList texts = {dishName, description, steps};
        for (const auto &entry : {qMakePair(QStringLiteral("过敏"), preferenceTerms(member.allergies)),
                                  qMakePair(QStringLiteral("忌口"), includeDislikes ? preferenceTerms(member.dislikes) : QStringList{})}) {
            for (const QString &term : entry.second) {
                for (const QString &text : texts) if (containsTerm(text, term)) return QStringLiteral("%1：%2（%3）").arg(entry.first, term, member.memberName);
                for (const QString &ingredient : ingredients) if (containsTerm(ingredient, term)) return QStringLiteral("%1：%2（%3）").arg(entry.first, term, member.memberName);
            }
        }
    }
    return {};
}

QString FamilyFoodSafety::conflictForMember(const FamilyPreference &member, const QString &dishName,
                                             const QString &description, const QString &steps,
                                             const QStringList &ingredients, bool includeDislikes) {
    return conflictForHousehold({member}, dishName, description, steps, ingredients, includeDislikes);
}
