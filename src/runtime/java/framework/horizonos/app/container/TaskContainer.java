package horizonos.app.container;

/** A Horizon OS task container (see TaskContainerManager): never made here. */
public final class TaskContainer {
  private TaskContainer() {}

  public boolean startActivity(android.content.Intent intent) {
    return false;
  }
  public android.content.ComponentName getTopActivity() {
    return null;
  }
  public void injectMotionEvent(android.view.MotionEvent event) {}
  public void setSurface(android.view.Surface surface) {}
  public void resize(int width, int height, int densityDpi) {}
  public void close() {}
}
