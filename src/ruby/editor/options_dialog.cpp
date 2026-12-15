#include "options_dialog.h"

#include "desktop_integration_dialog.h"
#include "doc_viewer_dialog.h"
#include "ruby/theme/ruby_theme.h"
#include "studio/project_manager.h"
#include "RubyShellBuildIdentity.h"
#if defined(AEVORA_HAS_RECAVER) && AEVORA_HAS_RECAVER
#include "caver/core/BuildInfo.h"
#endif

#include <QButtonGroup>
#include <QCheckBox>
#include <QFrame>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProcess>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace ruby::editor {
namespace {

constexpr auto kBlenderExecutable = "ruby_gg/blenderExecutable";
constexpr auto kBlenderMcp = "ruby_gg/blenderMcp";

QVBoxLayout* pageLayout(QWidget* page) {
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    return layout;
}

QLabel* description(QWidget* parent, const QString& text) {
    auto* label = new QLabel(text, parent);
    label->setProperty("role", "muted");
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

} // namespace

OptionsDialog::OptionsDialog(QWidget* parent)
    : QDialog(parent),
      m_title(new QLabel(this)),
      m_navigation(new QListWidget(this)),
      m_pages(new QStackedWidget(this)) {
    setObjectName(QStringLiteral("RubyOptions"));
    setWindowTitle(tr("Ruby Options"));
    resize(1060, 690);
    m_title->setProperty("role", "pageTitle");

    for (const auto& title : {tr("Appearance"), tr("Integrations"), tr("Desktop"),
                              tr("Help"), tr("Engine Docs"), tr("About")}) {
        m_navigation->addItem(title);
        m_pages->addWidget(new QWidget(m_pages));
    }
    m_navigation->setObjectName(QStringLiteral("RubyOptionsNavigation"));
    m_navigation->setAccessibleName(tr("Options pages"));
    m_navigation->setFixedWidth(158);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(8, 8, 16, 8);
    root->setSpacing(16);
    root->addWidget(m_navigation);
    auto* content = new QVBoxLayout;
    content->setSpacing(10);
    content->addWidget(m_title);
    content->addWidget(m_pages, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* close = buttons->button(QDialogButtonBox::Close);
    close->setIcon(QIcon());
    close->setAutoDefault(false);
    content->addWidget(buttons);
    root->addLayout(content, 1);

    auto* appearance = m_pages->widget(static_cast<int>(OptionsPage::Appearance));
    auto* appearanceLayout = pageLayout(appearance);
    auto* heading = new QLabel(tr("Editor theme"), appearance);
    heading->setProperty("role", "settingHeading");
    appearanceLayout->addWidget(heading);
    auto* themes = new QButtonGroup(appearance);
    themes->setObjectName(QStringLiteral("RubyThemePicker"));
    const auto themeDescription = [this](theme::ThemeId id) {
        switch (id) {
        case theme::ThemeId::CodeDark: return tr("Neutral dark surfaces with a cool blue accent.");
        case theme::ThemeId::DarkStudio: return tr("Ruby’s original blue-gray surfaces and rose accent.");
        case theme::ThemeId::Graphite: return tr("Blender-inspired charcoal panels and muted highlights.");
        case theme::ThemeId::FullBlack: return tr("Black surfaces with stronger dividers and brighter focus indicators.");
        case theme::ThemeId::LightStudio: return tr("Some icons and overlays may be hard to read. Use a dark theme for the best contrast.");
        }
        return QString();
    };
    const auto currentTheme = theme::get_current_theme();
    for (const auto id : theme::kThemeChoices) {
        const auto& palette = theme::get_palette(id);
        auto* row = new QFrame(appearance);
        row->setObjectName(QStringLiteral("ThemeChoice"));
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(10, 6, 10, 6);
        auto* choiceLayout = new QVBoxLayout;
        choiceLayout->setSpacing(2);
        auto* choice = new QRadioButton(QString::fromUtf8(palette.display_name), row);
        choice->setChecked(id == currentTheme);
        themes->addButton(choice, static_cast<int>(id));
        choiceLayout->addWidget(choice);
        auto* note = description(row, themeDescription(id));
        note->setContentsMargins(21, 0, 0, 0);
        choiceLayout->addWidget(note);
        rowLayout->addLayout(choiceLayout, 1);
        for (const auto* color : {palette.bg_darkest, palette.bg_medium, palette.bg_highlight, palette.accent}) {
            auto* swatch = new QFrame(row);
            swatch->setFixedSize(14, 14);
            // Swatches sample the candidate palette, independently of the active theme.
            swatch->setStyleSheet(QStringLiteral("background: %1; border: 1px solid %2; border-radius: 3px;")
                .arg(QString::fromLatin1(color), QString::fromLatin1(palette.border)));
            rowLayout->addWidget(swatch);
        }
        appearanceLayout->addWidget(row);
    }
    connect(themes, &QButtonGroup::idClicked, this, [](int id) {
        theme::apply_theme(static_cast<theme::ThemeId>(id));
    });
    appearanceLayout->addStretch();

    auto* integrations = m_pages->widget(static_cast<int>(OptionsPage::Integrations));
    auto* integrationLayout = pageLayout(integrations);
    auto* blender = new QLabel(tr("Blender and RubyForge"), integrations);
    blender->setProperty("role", "settingHeading");
    integrationLayout->addWidget(blender);
    integrationLayout->addWidget(description(integrations,
        tr("Open a POD, GLB or WorldMesh from the Asset Browser to start a RubyForge session.")));
    auto* path = new QLineEdit(QSettings().value(kBlenderExecutable).toString(), integrations);
    path->setPlaceholderText(tr("Find Blender on the system path"));
    auto* pathLayout = new QHBoxLayout;
    pathLayout->addWidget(path, 1);
    auto* browse = new QPushButton(tr("Browse…"), integrations);
    browse->setAutoDefault(false);
    pathLayout->addWidget(browse);
    auto* form = new QFormLayout;
    auto* pathLabel = new QLabel(tr("Blender executable"), integrations);
    pathLabel->setBuddy(path);
    form->addRow(pathLabel, pathLayout);
    integrationLayout->addLayout(form);
    connect(path, &QLineEdit::editingFinished, this, [path] {
        QSettings().setValue(kBlenderExecutable, path->text().trimmed());
    });
    connect(browse, &QPushButton::clicked, this, [this, path] {
        const auto file = QFileDialog::getOpenFileName(this, tr("Choose Blender executable"), path->text());
        if (file.isEmpty()) return;
        path->setText(file);
        QSettings().setValue(kBlenderExecutable, file);
    });
    auto* mcp = new QCheckBox(tr("Start Blender Lab MCP for RubyForge sessions"), integrations);
    mcp->setChecked(QSettings().value(kBlenderMcp, false).toBool());
    connect(mcp, &QCheckBox::toggled, this, [](bool enabled) { QSettings().setValue(kBlenderMcp, enabled); });
    integrationLayout->addWidget(mcp);
    auto* launch = new QPushButton(tr("Launch Blender"), integrations);
    launch->setAutoDefault(false);
    auto* launchStatus = new QLabel(integrations);
    launchStatus->setProperty("role", "error");
    launchStatus->setWordWrap(true);
    connect(launch, &QPushButton::clicked, this, [this, path, launchStatus] {
        const auto configured = path->text().trimmed();
        const auto executable = configured.isEmpty() ? QStandardPaths::findExecutable("blender") : configured;
        const bool started = !executable.isEmpty() && QProcess::startDetached(executable, {});
        launchStatus->setText(started ? QString() : tr("Blender could not start. Check the executable path."));
    });
    integrationLayout->addWidget(launch, 0, Qt::AlignLeft);
    integrationLayout->addWidget(launchStatus);
    integrationLayout->addSpacing(8);
    auto* recaver = new QLabel(tr("ReCaver"), integrations);
    recaver->setProperty("role", "settingHeading");
    integrationLayout->addWidget(recaver);
    auto& projects = ProjectManager::instance();
    const auto executableText = [this](const QString& executable) {
        return executable.isEmpty() ? tr("No ReCaver executable configured.") : executable;
    };
    auto* recaverPath = description(integrations, executableText(projects.recaver_executable()));
    recaverPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* recaverRow = new QHBoxLayout;
    recaverRow->addWidget(recaverPath, 1);
    auto* choose = new QPushButton(tr("Choose executable…"), integrations);
    choose->setAutoDefault(false);
    recaverRow->addWidget(choose);
    connect(choose, &QPushButton::clicked, this, [this, recaverPath, executableText] {
        auto& projects = ProjectManager::instance();
        if (projects.choose_recaver_executable(this))
            recaverPath->setText(executableText(projects.recaver_executable()));
    });
    integrationLayout->addLayout(recaverRow);
    integrationLayout->addStretch();

    auto* help = m_pages->widget(static_cast<int>(OptionsPage::Help));
    auto* helpLayout = pageLayout(help);
    auto* controls = new QLabel(tr("Scene viewport controls"), help);
    controls->setProperty("role", "settingHeading");
    helpLayout->addWidget(controls);
    auto* shortcuts = new QFormLayout;
    shortcuts->setVerticalSpacing(7);
    for (const auto& item : {
             std::pair{tr("Look around"), tr("Right-drag")},
             std::pair{tr("Pan"), tr("Middle-drag")},
             std::pair{tr("Zoom"), tr("Scroll wheel")},
             std::pair{tr("Fly"), tr("WASD + Q/E. Hold Shift to move faster.")},
             std::pair{tr("Add to selection"), tr("Ctrl-click or Ctrl-drag")},
             std::pair{tr("Select under the cursor"), tr("Alt-click")},
             std::pair{tr("Align the camera"), tr("Click an axis on the viewport cube")}
         }) {
        shortcuts->addRow(item.first, description(help, item.second));
    }
    helpLayout->addLayout(shortcuts);
    auto* docs = new QPushButton(tr("Open Engine Docs"), help);
    docs->setAutoDefault(false);
    connect(docs, &QPushButton::clicked, this, [this] { openPage(OptionsPage::EngineDocs); });
    helpLayout->addWidget(docs, 0, Qt::AlignLeft);
    helpLayout->addStretch();

    auto* about = m_pages->widget(static_cast<int>(OptionsPage::About));
    auto* aboutLayout = pageLayout(about);
    auto* product = new QLabel(tr("RubyShell / RubyGX"), about);
    product->setProperty("role", "settingHeading");
    aboutLayout->addWidget(product);
    aboutLayout->addWidget(description(about,
        tr("A desktop editor for ReCaver scenes, models, scripts and FileRift resources.")));
    aboutLayout->addWidget(description(about, QString::fromUtf8(RUBYSHELL_RUNTIME_BANNER)));
    aboutLayout->addWidget(description(about, QString::fromUtf8(RUBYSHELL_EDITION_STR)));
    aboutLayout->addWidget(description(about, tr("Shell: %1").arg(QString::fromUtf8(RUBYSHELL_BUILD_IDENTITY))));
#if defined(AEVORA_HAS_RECAVER) && AEVORA_HAS_RECAVER
    aboutLayout->addWidget(description(about,
        tr("Runtime: %1").arg(QString::fromUtf8(Caver::BuildInfo::Description()))));
#endif
    if (!QCoreApplication::applicationVersion().isEmpty())
        aboutLayout->addWidget(description(about, tr("Studio Package: %1").arg(QCoreApplication::applicationVersion())));
    aboutLayout->addStretch();

    connect(m_navigation, &QListWidget::currentRowChanged, this, &OptionsDialog::selectPage);
    m_navigation->setCurrentRow(static_cast<int>(OptionsPage::Appearance));
}

void OptionsDialog::openPage(OptionsPage page) {
    m_navigation->setCurrentRow(static_cast<int>(page));
    show();
    raise();
    activateWindow();
}

void OptionsDialog::selectPage(int index) {
    auto* page = m_pages->widget(index);
    if (!page) return;
    if (!page->layout()) {
        if (index == static_cast<int>(OptionsPage::EngineDocs)) {
            pageLayout(page)->addWidget(new DocViewerDialog(page, Qt::Widget));
        } else if (index == static_cast<int>(OptionsPage::Desktop)) {
            pageLayout(page)->addWidget(new DesktopIntegrationPanel(page));
        }
    }
    m_title->setText(m_navigation->item(index)->text());
    m_pages->setCurrentIndex(index);
}

} // namespace ruby::editor
