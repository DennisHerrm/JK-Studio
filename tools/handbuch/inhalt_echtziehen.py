"""ECHTZIEHEN (20.11.2026): Ziehen im Echtzeit-Licht - die Uebersetzungen ins Spanische und Tschechische des neuen Schritts auf der Seite
"Map editor: speed and real-time light" (inhalt_karte7.py)."""

ZIEHEN_EN = ("While you drag something with the mouse, the real-time light stays on in every frame. With shadow maps the shadow of the "
             "dragged part follows step by step; the light of shaders (sky, surface lights) and the shadows of the sun keep their state "
             "until you release the mouse button. Then everything is computed anew, and the picture is the same as if you had moved the "
             "part in one step.")

ES = {
    ZIEHEN_EN:
        "Mientras arrastras algo con el ratón, la luz en tiempo real sigue activa en cada fotograma. Con mapas de sombras, la sombra "
        "de la parte arrastrada la sigue poco a poco; la luz de los shaders (cielo, luces de superficie) y las sombras del sol se "
        "mantienen hasta que sueltas el botón del ratón. Entonces se calcula todo de nuevo, y la imagen es la misma que si hubieras "
        "movido la parte de una sola vez.",
}

CS = {
    ZIEHEN_EN:
        "Když něco táhneš myší, světlo v reálném čase zůstává zapnuté v každém snímku. Se stínovými mapami stín taženého dílu "
        "postupně následuje; světlo ze shaderů (obloha, plošná světla) a stíny slunce zůstanou, dokud nepustíš tlačítko myši. Pak "
        "se vše spočítá znovu a obraz je stejný, jako bys díl posunul jedním krokem.",
}
