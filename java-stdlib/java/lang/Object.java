package java.lang;

public class Object {
    public Object(){}

    public native final Class<?> getClass();
    public String toString(){
        return getClass().getName() + "@" + "";
    }
}
