#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCheckBox>
#include <QListWidget>
#include <QMainWindow>
#include <QMap>
#include <QSet>
#include <QSqlDatabase>
#include <QStringList>
#include <QVector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onMajorChanged();
    void onTransferSelectionChanged();
    void onRequiredItemChanged(QListWidgetItem *item);
    void onElectiveItemChanged(QListWidgetItem *item);
    void onExtraItemChanged(QListWidgetItem *item);
    void onResetClicked();
    void onAnyFilterChanged();

private:
    enum ItemRoles
    {
        CodeRole = Qt::UserRole + 1,
        BaseTextRole
    };

    struct SectionInfo
    {
        QString courseCode;
        QString classNumber;
        QString section;
        QString daysTimes;
        QString room;
        QString instructor;
        QString instructionMode;
        QString meetingDates;
        QString term;
        double rating = 0.0;
        bool hasRating = false;
        bool inPerson = false;
        bool writingIntensive = false;
    };

    struct CourseNode
    {
        QString code;
        QString name;
        int credits = 0;
        QString requirementType;
        QString collegeMajor;
        QString rawPrerequisites;
        QVector<QSet<QString>> prerequisiteGroups;
        QSet<QString> outgoing;
    };

    struct ScheduledCourse
    {
        CourseNode course;
        SectionInfo section;
        QString note;
        bool forced = false;
        bool writingIntensive = false;
        bool honorsTagged = false;
    };

    struct SemesterPlan
    {
        QString term;
        QVector<ScheduledCourse> courses;
        int totalCredits = 0;
        int inPersonCredits = 0;
    };

    struct PlanMetrics
    {
        int timeframePct = 0;
        int balancePct = 0;
        int timePct = 0;
        int ratingPct = 0;
    };

    struct GeneratedPlan
    {
        QString title;
        QVector<SemesterPlan> semesters;
        PlanMetrics metrics;
    };

    Ui::MainWindow *ui;

    QSqlDatabase m_db;

    QListWidget *m_requiredListWidget;
    QListWidget *m_electiveListWidget;
    QListWidget *m_extraListWidget;

    QCheckBox *m_cityCollegeCSCheckBox;
    QCheckBox *m_johnJayCSCheckBox;
    QCheckBox *m_johnJayDSCheckBox;

    QSet<QString> m_requiredCodes;
    QSet<QString> m_electiveCodes;
    QSet<QString> m_checkedElectiveCodes;
    QSet<QString> m_checkedExtraCodes;
    QSet<QString> m_removedRequiredCodes;

    QMap<QString, QSet<QString>> m_transferTagsForElectives;
    QMap<QString, QSet<QString>> m_transferTagsForExtras;
    QMap<QString, QString> m_extraBaseTextByCode;

    GeneratedPlan m_generatedPlan;
    bool m_hasGeneratedPlan = false;
    bool m_isLoading = false;

    void setupDatabase();
    void setupDynamicUi();
    void setupStaticControls();
    void setupPlanArea();
    void applyAppStyle();

    void loadDataForCurrentMajor();
    void resetPlannerState();
    void loadRequiredCourses(const QString &bmccMajor);
    void loadElectiveCourses(const QString &bmccMajor);
    void rebuildTransferDependentData();

    void clearListWidget(QListWidget *listWidget);
    void addCourseItem(QListWidget *listWidget,
                       const QString &code,
                       const QString &name,
                       const QString &credits,
                       bool checked);

    void chooseRandomElectives();
    int minimumElectiveCount() const;

    QString currentBmccMajorFullName() const;
    QString currentBmccMajorShortName() const;
    bool isMajorSelected() const;

    QStringList selectedTransferPrograms() const;
    QString collegeToValueForProgram(const QString &program) const;

    QString buildCourseText(const QString &code,
                            const QString &name,
                            const QString &credits) const;

    QString buildTaggedText(const QString &baseText,
                            const QSet<QString> &tags) const;

    bool courseExistsInCurriculaCategory(const QString &courseCode, const QString &collegeMajor) const;

    QString getCurriculaCourseName(const QString &courseCode, const QStringList &collegeMajors) const;
    QString getCurriculaCourseCredits(const QString &courseCode, const QStringList &collegeMajors) const;
    QString getEquivalentCourseForProgram(const QString &bmccCourseCode, const QString &program) const;

    void refreshElectiveTexts();
    void refreshExtraList();

    // schedule generator
    void regeneratePlans();
    QMap<QString, CourseNode> buildCourseGraph();
    QVector<QSet<QString>> parsePrerequisites(const QString &courseCode, const QString &raw) const;
    bool prerequisitesSatisfied(const CourseNode &course, const QSet<QString> &completed) const;
    QStringList buildStartingTermSequence() const;
    QString nextTerm(const QString &term) const;
    int creditCapForTerm(const QString &term) const;
    bool termAllowedByFilters(const QString &term) const;
    bool courseAvailableInTerm(const QString &courseCode, const QString &term) const;
    QVector<SectionInfo> getSectionsForCourseAndTerm(const QString &courseCode, const QString &term);
    QString detectTermFromMeetingDates(const QString &meetingDates) const;
    bool isStemCourse(const QString &courseCode) const;
    bool sectionIsInPerson(const QString &instructionMode) const;
    bool courseHasWritingIntensiveSection(const QString &courseCode);
    bool isGeneralWritingBackup(const QString &courseCode, const QString &courseName) const;
    bool isHonorsCandidate(const QString &courseCode) const;
    void enforceHonors(QMap<QString, CourseNode> &graph);
    GeneratedPlan generatePlan();
    QVector<QString> orderAvailableCourses(const QVector<QString> &available,
                                           const QMap<QString, CourseNode> &graph,
                                           const QSet<QString> &remaining);
    int courseDifficulty(const QString &courseCode) const;
    PlanMetrics computeMetrics(const QVector<SemesterPlan> &semesters) const;
    void annotateWritingAndHonors(QVector<SemesterPlan> &semesters);
    void clearPlanView();
    void renderCurrentPlan();
    QString buildMetricsSummary(const GeneratedPlan &plan) const;
    QString buildPlanSubtitle(const GeneratedPlan &plan) const;

    QWidget *createPlanLine(const QString &text, bool bold = false, const QString &role = "");
    void clearLayout(QLayout *layout);
    bool loadBmccCourseNode(const QString &courseCode, CourseNode &node) const;
    QStringList preferredBmccMajorsForCourseLookup() const;
    void normalizeElectiveSelectionForPlan();
    bool electiveCanBeScheduled(const QString &electiveCode) const;
    QSet<QString> buildBaseSelectedCodesWithoutElectives() const;
    bool graphCanScheduleCourse(const QMap<QString, CourseNode> &graph,
                                const QString &targetCourseCode) const;
    bool semesterAlreadyContainsCourse(const SemesterPlan &semester,
                                       const QString &courseCode) const;
    bool isWritingIntensiveSectionCode(const QString &sectionText) const;
    bool sectionConflicts(const SectionInfo &a, const SectionInfo &b) const;
    bool chooseBestSectionForSemester(const QString &courseCode,
                                      const QString &term,
                                      const QVector<ScheduledCourse> &existingCourses,
                                      SectionInfo &outSection);
    int remainingDescendantsCount(const QString &courseCode,
                                  const QMap<QString, CourseNode> &graph,
                                  const QSet<QString> &remaining) const;
    bool isLastSchedulableSemester(const QString &term,
                                   const QSet<QString> &remaining,
                                   const QMap<QString, CourseNode> &graph,
                                   const QSet<QString> &completed) const;
    bool isHonorsSectionCode(const QString &sectionText) const;
    bool courseHasHonorsSectionInTerm(const QString &courseCode, const QString &term) const;
    bool equivalentBelongsToProgram(const QString &targetCourseCode, const QString &program) const;
    int countWritingIntensiveCourses(const QVector<SemesterPlan> &semesters) const;
    bool semesterAlreadyHasWritingIntensive(const SemesterPlan &semester) const;
    int countMajorHonorsCourses(const QVector<SemesterPlan> &semesters) const;
    int countMajorHonorsCoursesInSemester(const SemesterPlan &semester) const;
    bool isAssumedGeneralEducationInPerson(const QString &courseCode) const;
};

#endif // MAINWINDOW_H
