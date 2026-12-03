#pragma once

#include <QtTest>

// Test class for RequirementsParser. Declared in a header (instead of relying
// on QTEST_GUILESS_MAIN inside the .cpp) so the three Requirements Manager
// test classes can share a single test binary - see test_main.cpp.
class TestParser : public QObject
{
    Q_OBJECT

private slots:
    void parseDirectory_fullMetadata();
    void parseDirectory_minimalAndDashFields();
    void parseDirectory_typedId();
    void parseDirectory_descriptionDialects();
    void parseDirectory_criteriaDialects();
    void parseDirectory_criteriaHeadingBulgarian();
    // REQ-SW-PL-110: a criterion lives in the criteria section, and a file the
    // walk could not read is reported instead of disappearing.
    void checkboxOutsideCriteriaSection_isProse();
    void parseDirectory_realTree_pl089HasTenCriteria();
    // REQ-SW-PL-111: a numbered criterion is tickable without new syntax.
    void tickNumberedCriterion_becomesCheckboxWithNumber();
    void tickMixedCriterionForms_hitsTheRightLine();
    // REQ-SW-PL-110 Fix 1: a candidate file that cannot be read is reported.
    void parseDirectory_reportsSkippedFiles();
    void parseDirectory_skipReasonMatchesCli();
    void parseDirectories_skippedDedupedAcrossRoots();
    void parseDirectory_nestedSubdirSection();
    void parseDirectory_traceabilityFields();
    void parseReferences_annotationWithComma();
    void parseReferences_multipleParents();
    void parseReferences_childrenAndNonRequirementId();
    void phaseStatus_allEmpty_false();
    void phaseStatus_dashAndWhitespace_false();
    void phaseStatus_allFilled_true();
    void phaseStatus_partialCode_only();
    void phaseStatus_trimmedNonEmpty_true();
    void parseDirectory_emptyDir();
    void generateNextId_scansActiveAndArchive();
    void generateNextId_typedIsolation();
    void moveToArchive_movesFile();
    void moveToActive_movesFile();
    void moveToArchive_neverOverwrites();
    void markDone_rollsBackWhenArchiveTargetExists();
    void moveToArchive_nestedSubdir();
    void moveRejectsWrongSection();
    void writeRequirement_roundTrip();
    void approveDraft_rewritesStatusAndApproval();
    void approveDraft_secondAcceptIsNoOp();
    void approveDraft_nonDraftNoOp();
    void approveDraft_missingStatus_error();
    void approveDraft_keepsCrlfBytes();
    void parseDirectory_createdAndRevision();
    void parseDirectory_legacyDateIsCreationAlias();
    void requestChangesDraft_appendsOneRowOnly();
    void requestChangesDraft_rejectsEmptyNoteAndNonDraft();
    void rejectDraft_cancelsAndArchives();
    void startContractChange_backToDraftWithHistory();
    void startContractChange_sealsApproval();
    void approveDraft_namesTheApprovedRevision();
    void parseDirectory_approvedRevisionAndBaseline();
    void appendHistoryRow_keepsRevision();
    // REQ-SW-PL-109 AC5: the four cases — number and seal, not numbers alone.
    void contract_statusRowAndTick_keepRevision();
    void contract_draftAndReapprove_keepRevision();
    void contract_acWord_bumpsRevision();
    void contract_technicalDetails_keepRevision();
    void contract_scopeField_isPartOfContract();
    void contract_scopeChange_bumpsRevision();
    void contract_hashIsPinned();
    void findFileById_survivesRename();
    void createdAliasDoesNotRewriteTheRealTree();
};
