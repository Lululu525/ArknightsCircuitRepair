class EventBinder {
  replaceAndBind(element, marker, eventName, handler, options = false) {
    if (!element || element.dataset[marker] === '1') return element;
    const clone = element.cloneNode(true);
    clone.dataset[marker] = '1';
    element.parentNode.replaceChild(clone, element);
    clone.addEventListener(eventName, handler, options);
    return clone;
  }

  bindOnce(element, marker, eventName, handler, options = false) {
    if (!element || element.dataset[marker] === '1') return;
    element.dataset[marker] = '1';
    element.addEventListener(eventName, handler, options);
  }
}

window.EventBinder = EventBinder;
