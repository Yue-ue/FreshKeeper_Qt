#include "family_food_safety.h"

#include <QRegularExpression>

namespace {
QString normalizedFoodText(QString text) {
    text.replace(QStringLiteral("番茄"), QStringLiteral("西红柿"));
    text.replace(QStringLiteral("马铃薯"), QStringLiteral("土豆"));
    text.replace(QStringLiteral("花生酱"), QStringLiteral("花生"));
    text.replace(QStringLiteral("土鸡蛋"), QStringLiteral("鸡蛋"));
    text.replace(QStringLiteral("生抽"), QStringLiteral("酱油 大豆 小麦"));
    text.replace(QStringLiteral("老抽"), QStringLiteral("酱油 大豆 小麦"));
    text.replace(QStringLiteral("酱油"), QStringLiteral("酱油 大豆 小麦"));
    text.replace(QStringLiteral("豆腐"), QStringLiteral("豆腐 大豆"));
    text.replace(QStringLiteral("面条"), QStringLiteral("面条 小麦"));
    text.replace(QStringLiteral("香油"), QStringLiteral("香油 芝麻"));
    return text;
}
bool containsTerm(const QString &text, const QString &term) {
    const QString normalized = normalizedFoodText(text);
    QString key = normalizedFoodText(term);
    // Common family-level names should also match the ingredient form.
    if (term == QStringLiteral("鸡蛋") || term == QStringLiteral("蛋类")) key = QStringLiteral("蛋");
    if (term == QStringLiteral("豆类") || term == QStringLiteral("大豆")) key = QStringLiteral("豆");
    if (term == QStringLiteral("乳制品") || term == QStringLiteral("牛奶")) key = QStringLiteral("奶");
    if (term == QStringLiteral("小麦")) key = QStringLiteral("小麦");
    return !key.isEmpty() && normalized.contains(key, Qt::CaseInsensitive);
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
