#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "../database/models.h"

namespace FamilyFoodSafety {

QStringList preferenceTerms(const QString &text);
bool conflicts(const FamilyPreference &member, const QString &dishName,
               const QString &description, const QString &steps,
               const QStringList &ingredients, QString *reason = nullptr);
QString conflictForHousehold(const QList<FamilyPreference> &members,
                             const QString &dishName, const QString &description,
                             const QString &steps, const QStringList &ingredients,
                             bool includeDislikes = true);
QString conflictForMember(const FamilyPreference &member, const QString &dishName,
                          const QString &description, const QString &steps,
                          const QStringList &ingredients, bool includeDislikes = true);

} // namespace FamilyFoodSafety
