package horizonos.app.container;

/**
 * Horizon OS's task containers: another app's activity shown on a panel. Meta's
 * Spatial SDK (PanelDisplayBase) asks Context.getSystemService for this manager
 * and, finding none, shows its panels through a VirtualDisplay instead. Venture
 * has no such service, so no manager or container is ever made; the types exist
 * because the SDK's methods name them, and a method naming a missing class could
 * not be converted (Lumenoir took no panel input, #196).
 */
public final class TaskContainerManager {
  private TaskContainerManager() {}

  public interface TaskContainerCallback {
    void onAutoReleased(TaskContainer container);
  }

  public TaskContainer createTaskContainer(android.app.Activity activity, int width, int height, int densityDpi,
                                           android.view.Surface surface, java.util.concurrent.Executor executor,
                                           TaskContainerCallback callback) {
    return createTaskContainer(activity, width, height, densityDpi, false, surface, executor, callback);
  }

  public TaskContainer createTaskContainer(android.app.Activity activity, int width, int height, int densityDpi,
                                           boolean secure, android.view.Surface surface,
                                           java.util.concurrent.Executor executor, TaskContainerCallback callback) {
    throw new UnsupportedOperationException("Horizon OS task containers are not available");
  }
}
