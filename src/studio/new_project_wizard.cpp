#include "new_project_wizard.h"
#include "studio_theme.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextEdit>
#include <QVBoxLayout>

NewProjectWizard::NewProjectWizard(QWidget* parent)
    : QDialog(parent), m_id(new QLineEdit(this)), m_name(new QLineEdit(this)),
      m_version(new QLineEdit("1.0", this)), m_author(new QLineEdit(this)),
      m_source(new QLineEdit(this)),
      m_description(new QTextEdit(this)), m_destination(new QLabel(this)),
      m_icon(new QLabel(this)), m_error(new QLabel(this)) {
    setWindowTitle(tr("New Project"));
    setMinimumWidth(500);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 22, 24, 20);
    layout->setSpacing(16);

    auto* form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setSpacing(10);
    m_name->setPlaceholderText(tr("My mod"));
    m_id->setPlaceholderText(tr("my-mod"));
    m_description->setAcceptRichText(false);
    m_description->setPlaceholderText(tr("Optional"));
    m_description->setFixedHeight(76);
    auto* sourceRow = new QHBoxLayout;
    m_source->setPlaceholderText(tr("Choose an original Swordigo APK or assets folder"));
    m_source->setText(ProjectManager::instance().vanilla_resources_dir());
    auto* chooseApk = new QPushButton(tr("Choose APK…"), this);
    auto* chooseFolder = new QPushButton(tr("Choose Folder…"), this);
    sourceRow->addWidget(m_source, 1);
    sourceRow->addWidget(chooseApk);
    sourceRow->addWidget(chooseFolder);
    form->addRow(tr("Vanilla assets"), sourceRow);
    connect(chooseApk, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getOpenFileName(this, tr("Choose Vanilla Swordigo APK"), {}, tr("Android APK (*.apk)"));
        if (!path.isEmpty()) m_source->setText(path);
    });
    connect(chooseFolder, &QPushButton::clicked, this, [this] {
        const auto path = QFileDialog::getExistingDirectory(this, tr("Choose Extracted Swordigo Assets"));
        if (!path.isEmpty()) m_source->setText(path);
    });
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Project ID"), m_id);
    form->addRow(tr("Version"), m_version);
    form->addRow(tr("Author"), m_author);
    form->addRow(tr("Description"), m_description);

    auto* iconRow = new QHBoxLayout;
    m_icon->setFixedSize(32, 32);
    m_icon->setPixmap(StudioTheme::app_logo(32));
    auto* choose = new QPushButton(tr("Choose Image…"), this);
    iconRow->addWidget(m_icon);
    iconRow->addWidget(choose);
    iconRow->addStretch();
    form->addRow(tr("Icon"), iconRow);

    m_destination->setWordWrap(true);
    m_destination->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form->addRow(tr("Folder"), m_destination);
    layout->addLayout(form);

    m_error->setProperty("role", "error");
    m_error->setWordWrap(true);
    m_error->hide();
    layout->addWidget(m_error);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    auto* createButton = new QPushButton(tr("Create Project"), this);
    createButton->setProperty("class", "primary");
    createButton->setObjectName("primaryButton");
    buttons->addButton(createButton, QDialogButtonBox::AcceptRole);
    buttons->button(QDialogButtonBox::Cancel)->setIcon(QIcon());
    createButton->setDefault(true);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &NewProjectWizard::create);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(choose, &QPushButton::clicked, this, &NewProjectWizard::choose_icon);
    connect(m_id, &QLineEdit::textChanged, this, &NewProjectWizard::update_destination);
    connect(m_name, &QLineEdit::textChanged, this, [this] { m_error->hide(); });
    update_destination();
    (m_source->text().isEmpty() ? m_source : m_name)->setFocus();
}

void NewProjectWizard::update_destination() {
    auto& projects = ProjectManager::instance();
    m_destination->setText(QDir(projects.projects_base_dir()).filePath(projects.sanitize_id(m_id->text())));
    m_error->hide();
}

void NewProjectWizard::choose_icon() {
    const auto path = QFileDialog::getOpenFileName(this, tr("Choose Project Icon"), {},
                                                  tr("Images (*.png *.jpg *.jpeg *.bmp *.svg)"));
    const QPixmap preview(path);
    if (preview.isNull()) return;
    m_icon_path = path;
    m_icon->setPixmap(preview.scaled(m_icon->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void NewProjectWizard::create() {
    auto& projects = ProjectManager::instance();
    const auto id = m_id->text().trimmed();
    const auto name = m_name->text().trimmed();
    const auto folder = QDir(projects.projects_base_dir()).filePath(id);
    QString error;
    if (!QFileInfo::exists(m_source->text().trimmed()))
        error = tr("Choose a vanilla Swordigo APK or an extracted assets folder.");
    else if (name.isEmpty())
        error = tr("Enter a project name.");
    else if (id.isEmpty() || id == "." || id == ".." || projects.sanitize_id(id) != id)
        error = tr("Use letters, numbers, dots, dashes, or underscores for the project ID.");
    else if (QFileInfo::exists(folder))
        error = tr("A project already exists at that location.");
    if (!error.isEmpty()) {
        m_error->setText(error);
        m_error->show();
        return;
    }
    m_project.id = id;
    m_project.name = name;
    m_project.version = m_version->text().trimmed();
    if (m_project.version.isEmpty()) m_project.version = "1.0";
    m_project.author = m_author->text().trimmed();
    m_project.description = m_description->toPlainText().trimmed();
    m_project.icon_path = m_icon_path;
    m_project.vanilla_source = m_source->text().trimmed();
    m_project.local_path = folder + '/';
    accept();
}
