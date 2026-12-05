"""Resolve application names from discovery metadata, without guessing categories."""
def parameters(rpc, name, arguments, gateway=True):
    if not gateway or name.startswith('cy_'):
        return {'name': name, 'arguments': arguments or {}}
    query = {'query': name}
    while True:
        response = rpc('tools/call', {'name': 'cy_tools_search', 'arguments': query})
        assert not response.get('isError'), response
        page = response['structuredContent']
        for tool in page['tools']:
            if tool['name'] == name or tool['name'].split('.', 1)[-1] == name:
                return {'name': 'cy_tools_call', 'arguments': {
                    'name': tool['name'], 'arguments': arguments or {}}}
        if not page.get('nextCursor'):
            raise AssertionError('Undiscoverable operation: ' + name)
        query['cursor'] = page['nextCursor']


def summaries(rpc, **filters):
    result, query = [], dict(filters)
    while True:
        page = rpc('tools/call', {'name': 'cy_tools_search', 'arguments': query})['structuredContent']
        result.extend(page['tools'])
        if not page.get('nextCursor'):
            return result
        query['cursor'] = page['nextCursor']
