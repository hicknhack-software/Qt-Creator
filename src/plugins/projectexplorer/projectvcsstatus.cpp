// License: GPL
#include "coreplugin/iversioncontrol.h"
#include "coreplugin/vcsmanager.h"
#include "coreplugin/editormanager/editormanager.h"
#include "projecttree.h"
#include "projectvcsstatus.h"
#include "projectmanager.h"
#include "project.h"

#include <QApplication>
#include <QJsonArray>
#include <QTimer>

namespace ProjectExplorer {

namespace {

QSet<FolderNode*> extractFolderNodes(const QHash<Utils::FilePath, Core::VcsChangeType> &fileChanges, Project *project)
{
    QSet<FolderNode*> result;
    if (fileChanges.empty()) {
        return result; // no changes
    }
    if (auto *containerNode = project->containerNode()) {
        result.insert(containerNode);
    }
    if (auto *projectNode = project->rootProjectNode()) {
        result.insert(projectNode);
    }
    for (auto it = fileChanges.keyBegin(); it != fileChanges.keyEnd(); ++it) {
        if (auto *fileNode = ProjectTree::nodeForFile(*it)) {
            for (auto *folderNode = fileNode->parentFolderNode(); folderNode; folderNode = folderNode->parentFolderNode()) {
                if (result.contains(folderNode)) {
                    break;
                }
                result.insert(folderNode);
            }
        }
    }
    return result;
}

} // namespace

ProjectVcsStatus::ProjectVcsStatus(QObject *parent) : QObject(parent)
{
    connect(Core::EditorManager::instance(), &Core::EditorManager::saved,
            this, &ProjectVcsStatus::checkStatus);
    connect(Core::VcsManager::instance(), &Core::VcsManager::repositoryChanged,
            this, &ProjectVcsStatus::checkStatus);
    connect(Core::VcsManager::instance(), &Core::VcsManager::topicChanged,
            this, &ProjectVcsStatus::checkStatus, Qt::QueuedConnection);
    connect(ProjectTree::instance(), &ProjectTree::subtreeChanged, this, [this](FolderNode *node) {
        checkStatus();
        updateProjectFolder(node);
    });
    connect(ProjectTree::instance(), &ProjectTree::currentProjectChanged,
            this, [&](ProjectExplorer::Project *project) {
                if (project != nullptr) {
                    m_currentProject = project->projectDirectory();
                }
                else {
                    m_currentProject.clear();
                }
            });
    connect(qApp, &QApplication::applicationStateChanged, this, [=](Qt::ApplicationState state) {
        if (state == Qt::ApplicationState::ApplicationActive) {
            checkStatus();
        }
    });
    connect(ProjectManager::instance(), &ProjectManager::projectAdded,
            this, [&] (ProjectExplorer::Project *project){
                auto projectPath = project->rootProjectDirectory();
                auto *vcs = Core::VcsManager::findVersionControlForDirectory(projectPath);
                if (!m_projectStatusCache.contains(projectPath) && vcs != nullptr) {
                    qDebug() << "Register project" << projectPath;
                    m_projectStatusCache.insert(projectPath, ProjectStatus{});
                }
            });
    connect(ProjectManager::instance(), &ProjectManager::projectRemoved,
            this, [&] (ProjectExplorer::Project *project){
                auto projectPath = project->rootProjectDirectory();
                auto iter = m_projectStatusCache.find(projectPath);
                if (iter != m_projectStatusCache.end()) {
                    qDebug() << "Deregister project" << projectPath;
                    m_projectStatusCache.erase(iter);
                }
            });
}

ProjectVcsStatus::~ProjectVcsStatus()
{}

ProjectVcsStatus *ProjectVcsStatus::instance()
{
    static ProjectVcsStatus *s_instance = new ProjectVcsStatus();
    return s_instance;
}

void ProjectVcsStatus::checkStatus()
{
    if (m_projectStatusCache.empty()) {
        return;
    }
    if (updateProjectStatusCache()) {
        emit vcsStatusChanged();
    }
}

void ProjectVcsStatus::updateProjectFolder(FolderNode *node)
{
    if (node == nullptr) {
        return;
    }
    auto *project = node->getProject();
    if (project == nullptr) {
        return;
    }
    auto projectPath = project->projectDirectory();
    auto cacheIter = m_projectStatusCache.find(projectPath);
    if (cacheIter == m_projectStatusCache.end()) {
        return;
    }
    auto &changeSet = cacheIter.value();
    changeSet.isFolderNodesCurrent = false;
}

Core::VcsChangeType ProjectVcsStatus::vcsStatusChanges(ProjectExplorer::Node *node) const
{
    using Core::VcsChangeType;
    if (node == nullptr) {
        return VcsChangeType::Unchanged;
    }
    auto *project = node->getProject();
    if (project == nullptr) {
        return VcsChangeType::Unchanged;
    }
    auto projectPath = project->projectDirectory();
    auto cacheIter = m_projectStatusCache.find(projectPath);
    if (cacheIter == m_projectStatusCache.end()) {
        return VcsChangeType::Unchanged;
    }
    auto &changeSet = cacheIter.value();
    if (auto *fileNode = node->asFileNode()) {
        auto filePath = fileNode->filePath();
        if (auto iter = changeSet.fileChanges.find(filePath); iter != changeSet.fileChanges.end()) {
            return iter.value();
        }
    }
    else if (auto *folderNode = node->asFolderNode()) {
        if (!changeSet.isFolderNodesCurrent) {
            changeSet.folderNodes = extractFolderNodes(changeSet.fileChanges, project);
            changeSet.isFolderNodesCurrent = true;
        }
        if (auto iter = changeSet.folderNodes.find(folderNode); iter != changeSet.folderNodes.end()) {
            return VcsChangeType::FolderContainsChanges;
        }
    }
    return VcsChangeType::Unchanged;
}

bool ProjectVcsStatus::updateProjectStatusCache()
{
    const auto &currentProject = m_currentProject;
    if (currentProject.isEmpty()) {
        return false;
    }
    FilePath topLevelDirectory;
    auto *vcs = Core::VcsManager::findVersionControlForDirectory(currentProject, &topLevelDirectory);
    if (vcs == nullptr) {
        return false;
    }
    auto newChangeSet = vcs->localChanges(topLevelDirectory);
    auto &changeSet = m_projectStatusCache[currentProject];
    if (newChangeSet == changeSet.fileChanges) {
        return false;
    }
    changeSet.fileChanges = newChangeSet;
    changeSet.isFolderNodesCurrent = false;
    return true;
}

} // namespace ProjectExplorer
