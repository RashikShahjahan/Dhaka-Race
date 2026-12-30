"""Common inputs for the painted custom nodes in Materials.py and Exterior.py."""
import unreal as u


def paint_inputs(material):
    edit = u.MaterialEditingLibrary

    def node(cls, x, y, **props):
        obj = edit.create_material_expression(material, cls, x, y)
        for name, value in props.items():
            obj.set_editor_property(name, value)
        return obj

    normal = node(u.MaterialExpressionVertexNormalWS, -2080, -440)
    form = node(u.MaterialExpressionVertexInterpolator, -1720, -440)
    if not edit.connect_material_expressions(normal, '', form, ''):
        raise RuntimeError('Cannot interpolate world normals')
    sun = node(u.MaterialExpressionVectorParameter, -1720, -230, parameter_name='PaintSun',
               default_value=u.LinearColor(0, 0, 1, 1))
    shade = node(u.MaterialExpressionVectorParameter, -1720, 40, parameter_name='PaintShade',
                 default_value=u.LinearColor(.46, .42, 1, 0))
    return dict(Form=(form, ''), PaintSun=(sun, ''), Strength=(sun, 'A'),
                PaintShade=(shade, ''), Damp=(shade, 'A'))
