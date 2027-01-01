#include "skillbarwidget.h"
#include "player.h"
#include "skill.h"
#include "SkillConfig.h"
#include "gameprogress.h"
#include "jsonparser.h"
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>

SkillBarWidget::SkillBarWidget(Player* player, QWidget *parent)
    : QWidget{parent}, m_player(player)
{
    setMouseTracking(true);
    initSlots();
}

void SkillBarWidget::initSlots()
{
    if(m_player == nullptr) return;

    const auto& skillSlots = m_player->getConfig().SkillSlots;
    m_skillIds.reserve(skillSlots.size());
    m_skillIcons.reserve(skillSlots.size());

    for(const auto& skillId : skillSlots)
    {
        m_skillIds.push_back(skillId);
        QPixmap icon(QStringLiteral(":/assets/images/ui/skills/icons/") + skillId);
        if(icon.isNull())
        {
            qDebug() << "SkillBarWidget::initSlots:icon is not found:"<< skillId;
        }
        m_skillIcons.push_back(icon);
    }
}

void SkillBarWidget::refresh()
{
    update();
}

void SkillBarWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    for(int slotIndex = 0; slotIndex < static_cast<int>(m_skillIds.size()); ++slotIndex)
    {
        paintSlot(painter, slotIndex);
    }
}

void SkillBarWidget::paintSlot(QPainter& painter, int slotIndex)
{
    const int SlotX = SLOT_MARGIN + slotIndex * (SLOT_SIZE + SLOT_SPACING);
    const int SlotY = SLOT_MARGIN;
    const QRect iconRect(SlotX, SlotY, SLOT_SIZE, SLOT_SIZE);

    bool isLearned = false;
    if(slotIndex < static_cast<int>(m_skillIds.size()))
    {
        QString skillId = m_skillIds[slotIndex];
        isLearned = (GameProgress::getInstance().getSkillLevel(skillId) >= 1);
    }

    if(!isLearned)
    {
        painter.setPen(QPen(QColor(120,120,120),2));
        painter.setBrush(QColor(60,60,60,200));
        painter.drawRoundedRect(iconRect,8,8);
    }else{
        if(slotIndex < static_cast<int>(m_skillIcons.size()) && !m_skillIcons[slotIndex].isNull())
        {
            QPixmap scaled = m_skillIcons[slotIndex].scaled(
                SLOT_SIZE, SLOT_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            painter.drawPixmap(iconRect, scaled);
        }
        paintCooldownOverlay(painter, slotIndex, iconRect);
        paintNoMpOverlay(painter, slotIndex, iconRect);
    }

    paintKeyLabel(painter, slotIndex, iconRect);
}

void SkillBarWidget::paintCooldownOverlay(QPainter& painter, int slotIndex, const QRect& iconRect)
{
    if(m_player == nullptr || slotIndex >= static_cast<int>(m_skillIds.size())) return;

    Skill* skill = m_player->getSkill(m_skillIds[slotIndex]);
    if(skill == nullptr) return;

    qreal ratio = skill->getCoolDownRatio();
    if(ratio <= 0.0) return;

    int startAngle = static_cast<int>((360.0 * ratio - 270.0) * 16.0);
    int spanAngle = - static_cast<int>(ratio * 360.0 * 16.0);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0,0,0,180));
    painter.drawPie(iconRect, startAngle, spanAngle);
}

void SkillBarWidget::paintNoMpOverlay(QPainter& painter, int slotIndex, const QRect& iconRect)
{
    if(m_player == nullptr || slotIndex >= static_cast<int>(m_skillIds.size())) return;

    Skill* skill = m_player->getSkill(m_skillIds[slotIndex]);
    if(skill == nullptr) return;

    int currentMp = m_player->getStats().runtime.mp;
    int mpCost = skill->getSkillCurrentMpCost();

    if(currentMp < mpCost)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0,0,100,120));
        painter.drawRect(iconRect);
    }
}

void SkillBarWidget::paintKeyLabel(QPainter& painter, int slotIndex, const QRect& iconRect)
{
    if(slotIndex >= static_cast<int>(KEY_LABLES.size())) return;

    const QRect keyRect(iconRect.left(), iconRect.bottom() +2, SLOT_SIZE, KEY_LABEL_HEIGHT);

    painter.setPen(Qt::white);
    QFont font(QStringLiteral("Microsoft YaHei"), 10, QFont::Bold);
    painter.setFont(font);
    painter.drawText(keyRect, Qt::AlignCenter, KEY_LABLES[slotIndex]);
}

int SkillBarWidget::getSlotAtPosition(const QPoint& pos) const
{
    for(int slotIndex = 0; slotIndex < static_cast<int>(m_skillIds.size()); ++slotIndex)
    {
        int slotX = SLOT_MARGIN + slotIndex * (SLOT_SIZE + SLOT_SPACING);
        QRect iconRect(slotX, SLOT_MARGIN, SLOT_SIZE, SLOT_SIZE);
        if(iconRect.contains(pos))
        {
            return slotIndex;
        }
    }
    return -1;
}

void SkillBarWidget::mouseMoveEvent(QMouseEvent* event)
{
    int slotIndex = getSlotAtPosition(event->pos());
    if(slotIndex >= 0)
    {
        QString tooltip = buildSkillToolTip(slotIndex);
        if(!tooltip.isEmpty())
        {
            QToolTip::showText(QCursor::pos(), tooltip, this);
        }else{
        QToolTip::hideText();
        }
    }else{
        QToolTip::hideText();
    }

    QWidget::mouseMoveEvent(event);
}

void SkillBarWidget::leaveEvent(QEvent* event)
{
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}

QString SkillBarWidget::buildSkillToolTip(int slotIndex) const
{
    if(m_player == nullptr || slotIndex >= static_cast<int>(m_skillIds.size())) return QString();

    QString skillId = m_skillIds[slotIndex];
    int level = GameProgress::getInstance().getSkillLevel(skillId);

    if(level < 1)
    {
        return QString();
    }

    Skill* skill = m_player->getSkill(skillId);
    if(skill == nullptr) return QString();

    const SkillConfig& config = skill->getConfig();
    qreal ratio = skill->getCoolDownRatio();
    qreal remainingCd = ratio * config.coolDown;

    QString toolTip;
    toolTip += QStringLiteral("技能：%1(%2 级)\n").arg(config.name).arg(level);
    toolTip += QStringLiteral("蓝耗：%1\n").arg(skill->getSkillCurrentMpCost());
    if(remainingCd > 0.01)
    {
        toolTip += QStringLiteral("CD: %1秒").arg(remainingCd, 0, 'f', 1);
    }else{
        toolTip += QStringLiteral("CD: 就绪");
    }
    return toolTip;
}