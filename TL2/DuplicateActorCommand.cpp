/**
 * DuplicateActorCommand.cpp
 * Alt+드래그로 액터를 복제하는 커맨드 구현
 */
#include "pch.h"
#include "DuplicateActorCommand.h"
#include "Actor.h"
#include "SelectionManager.h"
#include "GizmoActor.h"
#include "UI/UIManager.h"

DuplicateActorCommand::DuplicateActorCommand(UWorld* InWorld, AActor* InSourceActor)
    : SourceActor(InSourceActor)
    , DuplicatedActor(nullptr)
    , UndoTemplate(nullptr)
{
    EditorWorld = InWorld;
}

void DuplicateActorCommand::Execute()
{
    if (!EditorWorld)
    {
        UE_LOG("DuplicateActorCommand: EditorWorld is null");
        return;
    }

    // Redo 시 UndoTemplate 사용, 첫 실행 시 SourceActor 사용
    AActor* Template = (UndoTemplate != nullptr) ? UndoTemplate : SourceActor;

    if (!Template)
    {
        UE_LOG("DuplicateActorCommand: Template actor is null or deleted");
        return;
    }

    // 액터 복제
    DuplicatedActor = Cast<AActor>(Template->Duplicate());

    if (!DuplicatedActor)
    {
        UE_LOG("DuplicateActorCommand: Failed to duplicate actor");
        return;
    }

    // Redo 시: 저장된 Transform 복원
    if (UndoTemplate != nullptr)
    {
        DuplicatedActor->SetActorLocation(SavedLocation);
        DuplicatedActor->SetActorRotation(SavedRotation);
        DuplicatedActor->SetActorScale(SavedScale);
    }

    // 월드에 스폰
    EditorWorld->SpawnActor(DuplicatedActor);

    // 복제된 액터를 선택
    USelectionManager::GetInstance().ClearSelection();
    USelectionManager::GetInstance().SelectActor(DuplicatedActor);

    // 기즈모 타겟을 복제된 액터로 변경
    AGizmoActor* GizmoActor = EditorWorld->GetGizmoActor();
    if (GizmoActor)
    {
        GizmoActor->SetTargetActor(DuplicatedActor);
        GizmoActor->SetActorLocation(DuplicatedActor->GetActorLocation());
    }

    // UI 업데이트
    UUIManager::GetInstance().SetPickedActor(DuplicatedActor);

    UE_LOG("DuplicateActorCommand: Duplicated actor");
}

void DuplicateActorCommand::Undo()
{
    if (!EditorWorld)
    {
        UE_LOG("DuplicateActorCommand: EditorWorld is null");
        return;
    }

    if (!DuplicatedActor)
    {
        UE_LOG("DuplicateActorCommand: DuplicatedActor is null");
        return;
    }

    // Redo를 위해 DuplicatedActor의 복제본을 템플릿으로 저장
    if (!UndoTemplate)
    {
        UndoTemplate = Cast<AActor>(DuplicatedActor->Duplicate());
        if (!UndoTemplate)
        {
            UE_LOG("DuplicateActorCommand: Failed to create undo template");
        }
    }

    // Redo를 위해 복제된 액터의 최종 Transform 저장
    SavedLocation = DuplicatedActor->GetActorLocation();
    SavedRotation = DuplicatedActor->GetActorRotation();
    SavedScale = DuplicatedActor->GetActorScale();

    // 복제된 액터를 월드에서 삭제
    EditorWorld->DestroyActor(DuplicatedActor);

    UE_LOG("DuplicateActorCommand: Undone - Deleted duplicated actor");

    DuplicatedActor = nullptr;

    // 선택 해제
    USelectionManager::GetInstance().ClearSelection();

    // 기즈모 타겟 해제
    AGizmoActor* GizmoActor = EditorWorld->GetGizmoActor();
    if (GizmoActor)
    {
        GizmoActor->SetTargetActor(nullptr);
    }

    // UI 업데이트
    UUIManager::GetInstance().SetPickedActor(nullptr);
}
