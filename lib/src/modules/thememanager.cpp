#include "thememanager.h"

#include "theme_interface.h"
#include "settingsstore.h"
#include "mauimanutils.h"

#include <QDebug>
#include <QDBusPendingReply>

using namespace MauiMan;

ThemeManager::ThemeManager(QObject *parent) : QObject(parent)
  ,m_settings(new MauiMan::SettingsStore(this))
{
    connect(m_settings, &SettingsStore::settingsChanged, this, &ThemeManager::reloadSettings);

    auto server = MauiManUtils::instance();
    if (server->serverRunning())
        this->setConnections();
    else
        loadSettings();

    connect(server, &MauiManUtils::serverRunningChanged, this, [this](bool state) {
        if (state)
            this->setConnections();
    });
}

bool ThemeManager::sync(const QString &key, const QVariant &value)
{
    const bool adaptiveColorSchemeKey = key == QStringLiteral("setAdaptiveColorSchemeEnabled")
        || key == QStringLiteral("setAdaptiveColorSchemeSource");
    if (adaptiveColorSchemeKey && !m_adaptiveColorSchemeSupported)
    {
        if (!m_interface || !m_interface->isValid())
            return false;

        const QVariant themeVersion = m_interface->property("version");
        m_adaptiveColorSchemeSupported = themeVersion.isValid() && themeVersion.toUInt() >= 3u;
        if (!m_adaptiveColorSchemeSupported)
            return false;
    }

    if (m_interface && m_interface->isValid())
    {
        auto finishCall = [key](QDBusPendingReply<> reply) {
            reply.waitForFinished();
            if (!reply.isError())
            {
                return true;
            }

            qWarning() << "ThemeManager::sync failed for call" << key << ":" << reply.error().message();
            return false;
        };

        if (key == QStringLiteral("setStyleType"))
        {
            return finishCall(m_interface->setStyleType(value.toInt()));
        } else if (key == QStringLiteral("setAdaptiveColorSchemeEnabled"))
        {
            return finishCall(m_interface->setAdaptiveColorSchemeEnabled(value.toBool()));
        } else if (key == QStringLiteral("setAdaptiveColorSchemeSource"))
        {
            return finishCall(m_interface->setAdaptiveColorSchemeSource(value.toString()));
        } else if (key == QStringLiteral("setAccentColor"))
        {
            return finishCall(m_interface->setAccentColor(value.toString()));
        } else if (key == QStringLiteral("setIconTheme"))
        {
            return finishCall(m_interface->setIconTheme(value.toString()));
        } else if (key == QStringLiteral("setWindowControlsTheme"))
        {
            return finishCall(m_interface->setWindowControlsTheme(value.toString()));
        } else if (key == QStringLiteral("setEnableCSD"))
        {
            return finishCall(m_interface->setEnableCSD(value.toBool()));
        } else if (key == QStringLiteral("setBorderRadius"))
        {
            return finishCall(m_interface->setBorderRadius(value.toUInt()));
        } else if (key == QStringLiteral("setIconSize"))
        {
            return finishCall(m_interface->setIconSize(value.toUInt()));
        } else if (key == QStringLiteral("setEnableEffects"))
        {
            return finishCall(m_interface->setEnableEffects(value.toBool()));
        } else if (key == QStringLiteral("setPaddingSize"))
        {
            return finishCall(m_interface->setPaddingSize(value.toUInt()));
        } else if (key == QStringLiteral("setMarginSize"))
        {
            return finishCall(m_interface->setMarginSize(value.toUInt()));
        } else if (key == QStringLiteral("setSpacingSize"))
        {
            return finishCall(m_interface->setSpacingSize(value.toUInt()));
        } else if (key == QStringLiteral("setDefaultFont"))
        {
            return finishCall(m_interface->setDefaultFont(value.toString()));
        } else if (key == QStringLiteral("setSmallFont"))
        {
            return finishCall(m_interface->setSmallFont(value.toString()));
        } else if (key == QStringLiteral("setMonospacedFont"))
        {
            return finishCall(m_interface->setMonospacedFont(value.toString()));
        } else if (key == QStringLiteral("setCustomColorScheme"))
        {
            return finishCall(m_interface->setCustomColorScheme(value.toString()));
        } else if (key == QStringLiteral("setAllowCustomStyling"))
        {
            return finishCall(m_interface->setAllowCustomStyling(value.toBool()));
        } else if (key == QStringLiteral("setScrollBarOnLeft"))
        {
            return finishCall(m_interface->setScrollBarOnLeft(value.toBool()));
        }

        qWarning() << "ThemeManager::sync received unknown method key:" << key;
    }

    return false;
}

void ThemeManager::setConnections()
{
    if(m_interface)
    {
        m_interface->disconnect();
        m_interface->deleteLater();
        m_interface = nullptr;
    }

    m_interface = new OrgMauimanThemeInterface(QStringLiteral("org.mauiman.Manager"),
                                               QStringLiteral("/Theme"),
                                               QDBusConnection::sessionBus(),
                                               this);
    m_adaptiveColorSchemeSupported = false;

    if (m_interface->isValid())
    {
        // the server's version (adaptive colour scheme support) is read with the other
        // properties in loadSettings(), in one GetAll call
        connect(m_interface, &OrgMauimanThemeInterface::accentColorChanged, this, &ThemeManager::onAccentColorChanged);
        connect(m_interface, &OrgMauimanThemeInterface::iconThemeChanged, this, &ThemeManager::onIconThemeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::windowControlsThemeChanged, this, &ThemeManager::onWindowControlsThemeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::styleTypeChanged, this, &ThemeManager::onStyleTypeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::adaptiveColorSchemeEnabledChanged, this, &ThemeManager::onAdaptiveColorSchemeEnabledChanged);
        connect(m_interface, &OrgMauimanThemeInterface::adaptiveColorSchemeSourceChanged, this, &ThemeManager::onAdaptiveColorSchemeSourceChanged);
        connect(m_interface, &OrgMauimanThemeInterface::enableCSDChanged, this, &ThemeManager::onEnableCSDChanged);
        connect(m_interface, &OrgMauimanThemeInterface::borderRadiusChanged, this, &ThemeManager::onBorderRadiusChanged);
        connect(m_interface, &OrgMauimanThemeInterface::iconSizeChanged, this, &ThemeManager::onIconSizeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::paddingSizeChanged, this, &ThemeManager::onPaddingSizeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::marginSizeChanged, this, &ThemeManager::onMarginSizeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::spacingSizeChanged, this, &ThemeManager::onSpacingSizeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::enableEffectsChanged, this, &ThemeManager::onEnableEffectsChanged);
        connect(m_interface, &OrgMauimanThemeInterface::defaultFontChanged, this, &ThemeManager::onDefaultFontChanged);
        connect(m_interface, &OrgMauimanThemeInterface::smallFontChanged, this, &ThemeManager::onSmallFontChanged);
        connect(m_interface, &OrgMauimanThemeInterface::monospacedFontChanged, this, &ThemeManager::onMonospacedFontChanged);
        connect(m_interface, &OrgMauimanThemeInterface::customColorSchemeChanged, this, &ThemeManager::onCustomColorSchemeChanged);
        connect(m_interface, &OrgMauimanThemeInterface::allowCustomStylingChanged, this, &ThemeManager::onAllowCustomStylingChanged);
        connect(m_interface, &OrgMauimanThemeInterface::scrollBarOnLeftChanged, this, &ThemeManager::onScrollBarOnLeftChanged);
        reloadSettings();
    }
    else
    {
        loadSettings();
    }
}

void ThemeManager::reloadSettings()
{
    const int oldStyleType = m_styleType;
    const bool oldAdaptiveColorSchemeEnabled = m_adaptiveColorSchemeEnabled;
    const QString oldAdaptiveColorSchemeSource = m_adaptiveColorSchemeSource;
    const QColor oldAccentColor = m_accentColor;
    const QString oldIconTheme = m_iconTheme;
    const QString oldWindowControlsTheme = m_windowControlsTheme;
    const bool oldEnableCSD = m_enableCSD;
    const uint oldBorderRadius = m_borderRadius;
    const uint oldIconSize = m_iconSize;
    const uint oldPaddingSize = m_paddingSize;
    const uint oldMarginSize = m_marginSize;
    const uint oldSpacingSize = m_spacingSize;
    const bool oldEnableEffects = m_enableEffects;
    const QString oldDefaultFont = m_defaultFont;
    const QString oldSmallFont = m_smallFont;
    const QString oldMonospacedFont = m_monospacedFont;
    const QString oldCustomColorScheme = m_customColorScheme;
    const bool oldAllowCustomStyling = m_allowCustomStyling;
    const bool oldScrollBarOnLeft = m_scrollBarOnLeft;

    loadSettings();

    if (oldStyleType != m_styleType)
        Q_EMIT styleTypeChanged(m_styleType);
    if (oldAdaptiveColorSchemeEnabled != m_adaptiveColorSchemeEnabled)
        Q_EMIT adaptiveColorSchemeEnabledChanged(m_adaptiveColorSchemeEnabled);
    if (oldAdaptiveColorSchemeSource != m_adaptiveColorSchemeSource)
        Q_EMIT adaptiveColorSchemeSourceChanged(m_adaptiveColorSchemeSource);
    if (oldAccentColor != m_accentColor)
        Q_EMIT accentColorChanged(m_accentColor);
    if (oldIconTheme != m_iconTheme)
        Q_EMIT iconThemeChanged(m_iconTheme);
    if (oldWindowControlsTheme != m_windowControlsTheme)
        Q_EMIT windowControlsThemeChanged(m_windowControlsTheme);
    if (oldEnableCSD != m_enableCSD)
        Q_EMIT enableCSDChanged(m_enableCSD);
    if (oldBorderRadius != m_borderRadius)
        Q_EMIT borderRadiusChanged(m_borderRadius);
    if (oldIconSize != m_iconSize)
        Q_EMIT iconSizeChanged(m_iconSize);
    if (oldPaddingSize != m_paddingSize)
        Q_EMIT paddingSizeChanged(m_paddingSize);
    if (oldMarginSize != m_marginSize)
        Q_EMIT marginSizeChanged(m_marginSize);
    if (oldSpacingSize != m_spacingSize)
        Q_EMIT spacingSizeChanged(m_spacingSize);
    if (oldEnableEffects != m_enableEffects)
        Q_EMIT enableEffectsChanged(m_enableEffects);
    if (oldDefaultFont != m_defaultFont)
        Q_EMIT defaultFontChanged(m_defaultFont);
    if (oldSmallFont != m_smallFont)
        Q_EMIT smallFontChanged(m_smallFont);
    if (oldMonospacedFont != m_monospacedFont)
        Q_EMIT monospacedFontChanged(m_monospacedFont);
    if (oldCustomColorScheme != m_customColorScheme)
        Q_EMIT customColorSchemeChanged(m_customColorScheme);
    if (oldAllowCustomStyling != m_allowCustomStyling)
        Q_EMIT allowCustomStylingChanged(m_allowCustomStyling);
    if (oldScrollBarOnLeft != m_scrollBarOnLeft)
        Q_EMIT scrollBarOnLeftChanged(m_scrollBarOnLeft);
}

void ThemeManager::loadSettings()
{
    m_settings->beginModule(QStringLiteral("Theme"));

    if(m_interface && m_interface->isValid())
    {
        // When server is available, DBus properties are the source of truth. One GetAll
        // call instead of a blocking Get per property (21 round trips at every app start).
        const QVariantMap p = MauiManUtils::properties(QStringLiteral("/Theme"),
                                                       QString::fromLatin1(OrgMauimanThemeInterface::staticInterfaceName()));
        if (!p.isEmpty())
        {
            const QVariant themeVersion = p.value(QStringLiteral("version"));
            m_adaptiveColorSchemeSupported = themeVersion.isValid() && themeVersion.toUInt() >= 3u;
            m_accentColor = QColor(p.value(QStringLiteral("accentColor")).toString());
            m_styleType = p.value(QStringLiteral("styleType")).toInt();
            if (m_adaptiveColorSchemeSupported)
            {
                m_adaptiveColorSchemeEnabled = p.value(QStringLiteral("adaptiveColorSchemeEnabled")).toBool();
                m_adaptiveColorSchemeSource = p.value(QStringLiteral("adaptiveColorSchemeSource")).toString();
            }
            else
            {
                m_adaptiveColorSchemeEnabled = m_settings->load(QStringLiteral("AdaptiveColorSchemeEnabled"), m_adaptiveColorSchemeEnabled).toBool();
                m_adaptiveColorSchemeSource = m_settings->load(QStringLiteral("AdaptiveColorSchemeSource"), m_adaptiveColorSchemeSource).toString();
            }
            m_iconTheme = p.value(QStringLiteral("iconTheme")).toString();
            m_windowControlsTheme = p.value(QStringLiteral("windowControlsTheme")).toString();
            m_enableCSD = p.value(QStringLiteral("enableCSD")).toBool();
            m_borderRadius = p.value(QStringLiteral("borderRadius")).toUInt();
            m_iconSize = p.value(QStringLiteral("iconSize")).toUInt();
            m_paddingSize = p.value(QStringLiteral("paddingSize")).toUInt();
            m_marginSize = p.value(QStringLiteral("marginSize")).toUInt();
            m_spacingSize = p.value(QStringLiteral("spacingSize")).toUInt();
            m_enableEffects = p.value(QStringLiteral("enableEffects")).toBool();
            m_defaultFont = p.value(QStringLiteral("defaultFont")).toString();
            m_smallFont = p.value(QStringLiteral("smallFont")).toString();
            m_monospacedFont = p.value(QStringLiteral("monospacedFont")).toString();
            m_customColorScheme = p.value(QStringLiteral("customColorScheme")).toString();
            m_allowCustomStyling = p.value(QStringLiteral("allowCustomStyling")).toBool();
            m_scrollBarOnLeft = p.value(QStringLiteral("scrollBarOnLeft")).toBool();

            m_settings->endModule();
            return;
        }
    }

    // Offline fallback: use cached local settings until DBus service appears.
    m_accentColor = QColor(m_settings->load(QStringLiteral("AccentColor"), m_accentColor.name()).toString());
    m_styleType = m_settings->load(QStringLiteral("StyleType"), m_styleType).toInt();
    m_iconTheme = m_settings->load(QStringLiteral("IconTheme"), m_iconTheme).toString();
    m_windowControlsTheme = m_settings->load(QStringLiteral("WindowControlsTheme"), m_windowControlsTheme).toString();
    m_enableCSD = m_settings->load(QStringLiteral("EnableCSD"), m_enableCSD).toBool();
    m_borderRadius = m_settings->load(QStringLiteral("BorderRadius"), m_borderRadius).toUInt();
    m_iconSize = m_settings->load(QStringLiteral("IconSize"), m_iconSize).toUInt();
    m_paddingSize = m_settings->load(QStringLiteral("PaddingSize"), m_paddingSize).toUInt();
    m_marginSize = m_settings->load(QStringLiteral("MarginSize"), m_marginSize).toUInt();
    m_spacingSize = m_settings->load(QStringLiteral("SpacingSize"), m_spacingSize).toUInt();
    m_adaptiveColorSchemeEnabled = m_settings->load(QStringLiteral("AdaptiveColorSchemeEnabled"), m_adaptiveColorSchemeEnabled).toBool();
    m_adaptiveColorSchemeSource = m_settings->load(QStringLiteral("AdaptiveColorSchemeSource"), m_adaptiveColorSchemeSource).toString();
    m_enableEffects = m_settings->load(QStringLiteral("EnableEffects"), m_enableEffects).toBool();
    m_defaultFont = m_settings->load(QStringLiteral("DefaultFont"), m_defaultFont).toString();
    m_smallFont = m_settings->load(QStringLiteral("SmallFont"), m_smallFont).toString();
    m_monospacedFont = m_settings->load(QStringLiteral("MonospacedFont"), m_monospacedFont).toString();
    m_customColorScheme = m_settings->load(QStringLiteral("CustomColorScheme"), m_customColorScheme).toString();
    m_scrollBarOnLeft = m_settings->load(QStringLiteral("ScrollBarOnLeft"), m_scrollBarOnLeft).toBool();
    m_settings->endModule();
}

int ThemeManager::styleType() const
{
    return m_styleType;
}

void ThemeManager::setStyleType(int newStyleType)
{
    if (m_styleType == newStyleType)
        return;

    m_styleType = newStyleType;
    if (!sync(QStringLiteral("setStyleType"), newStyleType))
    {
        // Persist locally only when DBus write fails/unavailable.
        m_settings->beginModule(QStringLiteral("Theme"));
        m_settings->save(QStringLiteral("StyleType"), m_styleType);
        m_settings->endModule();
    }
    Q_EMIT styleTypeChanged(m_styleType);
}

bool ThemeManager::adaptiveColorSchemeEnabled() const
{
    return m_adaptiveColorSchemeEnabled;
}

void ThemeManager::setAdaptiveColorSchemeEnabled(bool enabled)
{
    if (m_adaptiveColorSchemeEnabled == enabled)
        return;

    m_adaptiveColorSchemeEnabled = enabled;
    if (!sync(QStringLiteral("setAdaptiveColorSchemeEnabled"), m_adaptiveColorSchemeEnabled))
    {
        m_settings->beginModule(QStringLiteral("Theme"));
        m_settings->save(QStringLiteral("AdaptiveColorSchemeEnabled"), m_adaptiveColorSchemeEnabled);
        m_settings->endModule();
    }
    Q_EMIT adaptiveColorSchemeEnabledChanged(m_adaptiveColorSchemeEnabled);
}

const QString &ThemeManager::adaptiveColorSchemeSource() const
{
    return m_adaptiveColorSchemeSource;
}

void ThemeManager::setAdaptiveColorSchemeSource(const QString &source)
{
    if (m_adaptiveColorSchemeSource == source)
        return;

    m_adaptiveColorSchemeSource = source;
    if (!sync(QStringLiteral("setAdaptiveColorSchemeSource"), m_adaptiveColorSchemeSource))
    {
        m_settings->beginModule(QStringLiteral("Theme"));
        m_settings->save(QStringLiteral("AdaptiveColorSchemeSource"), m_adaptiveColorSchemeSource);
        m_settings->endModule();
    }
    Q_EMIT adaptiveColorSchemeSourceChanged(m_adaptiveColorSchemeSource);
}

QColor ThemeManager::accentColor() const
{
    return m_accentColor;
}

void ThemeManager::setAccentColor(const QColor &newAccentColor)
{
    if (m_accentColor == newAccentColor)
        return;

    m_accentColor = newAccentColor;
    if (!sync(QStringLiteral("setAccentColor"), m_accentColor.name()))
    {
        m_settings->save(QStringLiteral("AccentColor"), m_accentColor.name());
    }
    Q_EMIT accentColorChanged(m_accentColor);
}

void ThemeManager::resetAccentColor()
{
    this->setAccentColor(QColor(ThemeManager::DefaultValues::accentColor));
}

const QString &ThemeManager::iconTheme() const
{
    return m_iconTheme;
}

void ThemeManager::setIconTheme(const QString &newIconTheme)
{
    if (m_iconTheme == newIconTheme)
        return;

    m_iconTheme = newIconTheme;
    if (!sync(QStringLiteral("setIconTheme"), m_iconTheme))
    {
        m_settings->save(QStringLiteral("IconTheme"), m_iconTheme);
    }
    Q_EMIT iconThemeChanged(m_iconTheme);
}

const QString &ThemeManager::windowControlsTheme() const
{
    return m_windowControlsTheme;
}

void ThemeManager::setWindowControlsTheme(const QString &newWindowControlsTheme)
{
    if (m_windowControlsTheme == newWindowControlsTheme)
        return;

    m_windowControlsTheme = newWindowControlsTheme;
    if (!sync(QStringLiteral("setWindowControlsTheme"), m_windowControlsTheme))
    {
        m_settings->save(QStringLiteral("WindowControlsTheme"), m_windowControlsTheme);
    }
    Q_EMIT windowControlsThemeChanged(m_windowControlsTheme);
}

bool ThemeManager::enableCSD() const
{
    return m_enableCSD;
}

void ThemeManager::setEnableCSD(bool enableCSD)
{
    if (m_enableCSD == enableCSD)
        return;

    m_enableCSD = enableCSD;
    if (!sync(QStringLiteral("setEnableCSD"), m_enableCSD))
    {
        m_settings->save(QStringLiteral("EnableCSD"), m_enableCSD);
    }
    Q_EMIT enableCSDChanged(m_enableCSD);
}

void ThemeManager::onStyleTypeChanged(const int &newStyleType)
{
    if (m_styleType == newStyleType)
        return;

    m_styleType = newStyleType;
    Q_EMIT styleTypeChanged(m_styleType);
}

void ThemeManager::onAdaptiveColorSchemeEnabledChanged(bool enabled)
{
    if (m_adaptiveColorSchemeEnabled == enabled)
        return;

    m_adaptiveColorSchemeEnabled = enabled;
    Q_EMIT adaptiveColorSchemeEnabledChanged(m_adaptiveColorSchemeEnabled);
}

void ThemeManager::onAdaptiveColorSchemeSourceChanged(const QString &source)
{
    if (m_adaptiveColorSchemeSource == source)
        return;

    m_adaptiveColorSchemeSource = source;
    Q_EMIT adaptiveColorSchemeSourceChanged(m_adaptiveColorSchemeSource);
}

void ThemeManager::onAccentColorChanged(const QString &newAccentColor)
{
    const QColor incoming(newAccentColor);
    if (m_accentColor == incoming)
        return;

    m_accentColor = incoming;
    Q_EMIT accentColorChanged(m_accentColor);
}

void ThemeManager::onWindowControlsThemeChanged(const QString &newWindowControlsTheme)
{
    if (m_windowControlsTheme == newWindowControlsTheme)
        return;

    m_windowControlsTheme = newWindowControlsTheme;
    Q_EMIT windowControlsThemeChanged(m_windowControlsTheme);
}

void ThemeManager::onIconThemeChanged(const QString &newIconTheme)
{
    if (m_iconTheme == newIconTheme)
        return;

    m_iconTheme = newIconTheme;
    Q_EMIT iconThemeChanged(m_iconTheme);
}

void ThemeManager::onEnableCSDChanged(const bool &enableCSD)
{
    if (m_enableCSD == enableCSD)
        return;

    m_enableCSD = enableCSD;
    Q_EMIT enableCSDChanged(m_enableCSD);
}

void ThemeManager::onAllowCustomStylingChanged(bool allowCustomStyling)
{
    if (m_allowCustomStyling == allowCustomStyling)
        return;

    m_allowCustomStyling = allowCustomStyling;
    Q_EMIT allowCustomStylingChanged(m_allowCustomStyling);
}

void ThemeManager::onScrollBarOnLeftChanged(bool scrollBarOnLeft)
{
    if (m_scrollBarOnLeft == scrollBarOnLeft)
        return;

    m_scrollBarOnLeft = scrollBarOnLeft;
    Q_EMIT scrollBarOnLeftChanged(m_scrollBarOnLeft);
}

void ThemeManager::onBorderRadiusChanged(const uint &radius)
{
    if (m_borderRadius == radius)
        return;
    m_borderRadius = radius;
    Q_EMIT borderRadiusChanged(m_borderRadius);
}

void ThemeManager::onIconSizeChanged(const uint &size)
{
    if (m_iconSize == size)
        return;
    m_iconSize = size;
    Q_EMIT iconSizeChanged(m_iconSize);
}

void ThemeManager::onPaddingSizeChanged(const uint &paddingSize)
{
    if (m_paddingSize == paddingSize)
        return;

    m_paddingSize = paddingSize;
    Q_EMIT paddingSizeChanged(m_paddingSize);
}

void ThemeManager::onMarginSizeChanged(const uint &marginSize)
{
    if (m_marginSize == marginSize)
        return;

    m_marginSize = marginSize;
    Q_EMIT marginSizeChanged(m_marginSize);
}

void ThemeManager::onSpacingSizeChanged(const uint &spacingSize)
{
    if (m_spacingSize == spacingSize)
        return;

    m_spacingSize = spacingSize;
    Q_EMIT spacingSizeChanged(m_spacingSize);
}

void ThemeManager::onEnableEffectsChanged(bool enableEffects)
{
    if (m_enableEffects == enableEffects)
        return;

    m_enableEffects = enableEffects;
    Q_EMIT enableEffectsChanged(m_enableEffects);
}

void ThemeManager::onDefaultFontChanged(const QString &font)
{
    if (m_defaultFont == font)
        return;

    m_defaultFont = font;
    Q_EMIT defaultFontChanged(m_defaultFont);
}

void ThemeManager::onSmallFontChanged(const QString &font)
{
    if (m_smallFont == font)
        return;

    m_smallFont = font;
    Q_EMIT smallFontChanged(m_smallFont);
}

void ThemeManager::onMonospacedFontChanged(const QString &font)
{
    if (m_monospacedFont == font)
        return;

    m_monospacedFont = font;
    Q_EMIT monospacedFontChanged(m_monospacedFont);
}

void ThemeManager::onCustomColorSchemeChanged(const QString &scheme)
{
    if (m_customColorScheme == scheme)
        return;

    m_customColorScheme = scheme;
    Q_EMIT customColorSchemeChanged(m_customColorScheme);
}

uint ThemeManager::borderRadius() const
{
    return m_borderRadius;
}

void ThemeManager::setBorderRadius(uint newBorderRadius)
{
    if (m_borderRadius == newBorderRadius)
        return;
    m_borderRadius = newBorderRadius;
    if (!sync(QStringLiteral("setBorderRadius"), m_borderRadius))
    {
        m_settings->save(QStringLiteral("BorderRadius"), m_borderRadius);
    }
    Q_EMIT borderRadiusChanged(m_borderRadius);
}

void ThemeManager::resetBorderRadius()
{
    this->setBorderRadius(ThemeManager::DefaultValues::borderRadius);
}

uint ThemeManager::iconSize() const
{
    return m_iconSize;
}

void ThemeManager::setIconSize(uint newIconSize)
{
    if (m_iconSize == newIconSize)
        return;
    m_iconSize = newIconSize;
    if (!sync(QStringLiteral("setIconSize"), m_iconSize))
    {
        m_settings->save(QStringLiteral("IconSize"), m_iconSize);
    }
    Q_EMIT iconSizeChanged(m_iconSize);
}

bool ThemeManager::enableEffects() const
{
    return m_enableEffects;
}

void ThemeManager::setEnableEffects(bool enableEffects)
{
    if (m_enableEffects == enableEffects)
        return;

    m_enableEffects = enableEffects;
    if (!sync(QStringLiteral("setEnableEffects"), m_enableEffects))
    {
        m_settings->save(QStringLiteral("EnableEffects"), m_enableEffects);
    }
    Q_EMIT enableEffectsChanged(m_enableEffects);
}

uint ThemeManager::paddingSize() const
{
    return m_paddingSize;
}

uint ThemeManager::marginSize() const
{
    return m_marginSize;
}

void ThemeManager::setPaddingSize(uint paddingSize)
{
    if (m_paddingSize == paddingSize)
        return;

    m_paddingSize = paddingSize;
    if (!sync(QStringLiteral("setPaddingSize"), m_paddingSize))
    {
        m_settings->save(QStringLiteral("PaddingSize"), m_paddingSize);
    }
    Q_EMIT paddingSizeChanged(m_paddingSize);
}

void ThemeManager::resetPaddingSize()
{
    this->setPaddingSize(ThemeManager::DefaultValues::paddingSize);
}

void ThemeManager::setMarginSize(uint marginSize)
{
    if (m_marginSize == marginSize)
        return;

    m_marginSize = marginSize;
    if (!sync(QStringLiteral("setMarginSize"), m_marginSize))
    {
        m_settings->save(QStringLiteral("MarginSize"), m_marginSize);
    }
    Q_EMIT marginSizeChanged(m_marginSize);
}

void ThemeManager::resetMarginSize()
{
    this->setMarginSize(ThemeManager::DefaultValues::marginSize);
}

uint ThemeManager::spacingSize() const
{
    return m_spacingSize;
}

void ThemeManager::setSpacingSize(uint spacingSize)
{
    if (m_spacingSize == spacingSize)
        return;

    m_spacingSize = spacingSize;
    if (!sync(QStringLiteral("setSpacingSize"), m_spacingSize))
    {
        m_settings->save(QStringLiteral("SpacingSize"), m_spacingSize);
    }
    Q_EMIT spacingSizeChanged(m_spacingSize);
}

void ThemeManager::resetSpacingSize()
{
    this->setSpacingSize(ThemeManager::DefaultValues::spacingSize);
}

void ThemeManager::resetSPacingSize()
{
    this->resetSpacingSize();
}

QString ThemeManager::defaultFont() const
{
    return m_defaultFont;
}

QString ThemeManager::smallFont() const
{
    return m_smallFont;
}

QString ThemeManager::monospacedFont() const
{
    return m_monospacedFont;
}

void ThemeManager::setDefaultFont(const QString &defaultFont)
{
    if (m_defaultFont == defaultFont)
        return;

    m_defaultFont = defaultFont;
    if (!sync(QStringLiteral("setDefaultFont"), m_defaultFont))
    {
        m_settings->save(QStringLiteral("DefaultFont"), m_defaultFont);
    }
    Q_EMIT defaultFontChanged(m_defaultFont);
}

void ThemeManager::resetDefaultFont()
{
    setDefaultFont(ThemeManager::DefaultValues::defaultFont);
}

void ThemeManager::setSmallFont(const QString &smallFont)
{
    if (m_smallFont == smallFont)
        return;

    m_smallFont = smallFont;
    if (!sync(QStringLiteral("setSmallFont"), m_smallFont))
    {
        m_settings->save(QStringLiteral("SmallFont"), m_smallFont);
    }
    Q_EMIT smallFontChanged(m_smallFont);
}

void ThemeManager::resetSmallFont()
{
    setSmallFont(ThemeManager::DefaultValues::smallFont);
}

void ThemeManager::setMonospacedFont(const QString &monospacedFont)
{
    if (m_monospacedFont == monospacedFont)
        return;

    m_monospacedFont = monospacedFont;
    if (!sync(QStringLiteral("setMonospacedFont"), m_monospacedFont))
    {
        m_settings->save(QStringLiteral("MonospacedFont"), m_monospacedFont);
    }
    Q_EMIT monospacedFontChanged(m_monospacedFont);
}

void ThemeManager::resetMonospacedFont()
{
    setMonospacedFont(ThemeManager::DefaultValues::monospacedFont);
}

QString ThemeManager::customColorScheme() const
{
    return m_customColorScheme;
}

void ThemeManager::setCustomColorScheme(const QString &customColorScheme)
{
    if (m_customColorScheme == customColorScheme)
        return;

    m_customColorScheme = customColorScheme;
    if (!sync(QStringLiteral("setCustomColorScheme"), m_customColorScheme))
    {
        m_settings->save(QStringLiteral("CustomColorScheme"), m_customColorScheme);
    }
    Q_EMIT customColorSchemeChanged(m_customColorScheme);
}

bool ThemeManager::allowCustomStyling() const
{
    return m_allowCustomStyling;
}

void ThemeManager::setAllowCustomStyling(bool value)
{
    if (m_allowCustomStyling == value)
        return;

    m_allowCustomStyling = value;
    if (!sync(QStringLiteral("setAllowCustomStyling"), m_allowCustomStyling))
    {
        m_settings->save(QStringLiteral("AllowCustomStyling"), m_allowCustomStyling);
    }
    Q_EMIT allowCustomStylingChanged(m_allowCustomStyling);
}

bool ThemeManager::scrollBarOnLeft() const
{
    return m_scrollBarOnLeft;
}

void ThemeManager::setScrollBarOnLeft(bool value)
{
    if (m_scrollBarOnLeft == value)
        return;

    m_scrollBarOnLeft = value;
    if (!sync(QStringLiteral("setScrollBarOnLeft"), m_scrollBarOnLeft))
    {
        m_settings->beginModule(QStringLiteral("Theme"));
        m_settings->save(QStringLiteral("ScrollBarOnLeft"), m_scrollBarOnLeft);
        m_settings->endModule();
    }
    Q_EMIT scrollBarOnLeftChanged(m_scrollBarOnLeft);
}

void MauiMan::ThemeManager::resetIconSize()
{
    this->setIconSize(ThemeManager::DefaultValues::iconSize);
}
