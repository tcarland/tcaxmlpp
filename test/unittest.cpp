/**
  * @file unittest.cpp
  *
  * Self-contained unit tests for tcaxmlpp. Run from the 'test' directory,
  * as it relies on the fixtures test.xml, test.dtd and test-invalid.xml.
  * Exits with 0 when all checks pass, or 1 on any failure.
  *
  * Copyright(c) 2008-2026 Timothy Charlton Arland <tcarland@gmail.com>
  *
  * @section LICENSE
  *
  * This file is part of tcaxmlpp.
  *
  * tcaxmlpp is free software: you can redistribute it and/or modify
  * it under the terms of the GNU Lesser General Public License as
  * published by the Free Software Foundation, either version 3 of
  * the License, or (at your option) any later version.
  *
  * tcaxmlpp is distributed in the hope that it will be useful,
  * but WITHOUT ANY WARRANTY; without even the implied warranty of
  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  * GNU Lesser General Public License for more details.
  *
  * You should have received a copy of the GNU Lesser General Public
  * License along with tcaxmlpp.
  * If not, see <http://www.gnu.org/licenses/>.
 **/
#include <cstdio>
#include <string>
#include <type_traits>

#include "XmlDocument.h"
#include "XmlDocNode.h"
using namespace tcaxmlpp;


static_assert( ! std::is_copy_constructible<XmlDocument>::value,  "XmlDocument is copyable" );
static_assert( ! std::is_copy_assignable<XmlDocument>::value,     "XmlDocument is assignable" );
static_assert( ! std::is_copy_constructible<XmlNode>::value,      "XmlNode is copyable" );
static_assert( ! std::is_copy_assignable<XmlNode>::value,         "XmlNode is assignable" );
static_assert( ! std::is_copy_constructible<XmlAttribute>::value, "XmlAttribute is copyable" );
static_assert( ! std::is_copy_assignable<XmlAttribute>::value,    "XmlAttribute is assignable" );


static int  Checks   = 0;
static int  Failures = 0;

#define CHECK(expr)                                                     \
    do {                                                                \
        ++Checks;                                                       \
        if ( ! (expr) ) {                                               \
            ++Failures;                                                 \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);    \
        }                                                               \
    } while ( 0 )


static const char * TestXml     = "test.xml";
static const char * TestDtd     = "test.dtd";
static const char * InvalidXml  = "test-invalid.xml";
static const char * CreatedXml  = "unittest-created.xml";
static const char * RootedXml   = "unittest-rooted.xml";



static bool
allDocNodes ( XmlNode * node, XmlDocument * doc )
{
    XmlDocNode * dn = dynamic_cast<XmlDocNode*>(node);

    if ( dn == nullptr || dn->getDocument() != doc )
        return false;

    for ( XmlNode * kid : *node )
    {
        if ( ! allDocNodes(kid, doc) )
            return false;
    }

    return true;
}

// ----------------------------------------------------------------------

static void
testParsing()
{
    const std::string xml = "<a><b x=\"1\"/></a>";

    XmlDocument f;
    CHECK( f.initDocument(TestXml) );
    CHECK( f.documentIsValid() );
    CHECK( f.getRootNode() && f.getRootNode()->getNodeName() == "tnms" );
    CHECK( f.getRootNode()->getAttr("version") == "0.1" );

    XmlDocument m(xml.c_str(), xml.size());
    CHECK( m.NodeToString(m.getRootNode()) == xml );

    // re-reading replaces the existing document
    CHECK( m.readMemory("<q/>", 4) );
    CHECK( m.NodeToString(m.getRootNode()) == "<q/>" );

    XmlDocument bad;
    CHECK( ! bad.readMemory("<a><b></a>", 10) );
    CHECK( ! bad.getErrorStr().empty() );
    CHECK( bad.getRootNode() == nullptr && ! bad.documentIsValid() );

    XmlDocument nul;
    CHECK( ! nul.readMemory(nullptr, 0) );

    XmlDocument missing;
    CHECK( ! missing.readFile("does-not-exist.xml") );
    CHECK( missing.getErrorStr().find("not found") != std::string::npos );
    CHECK( ! missing.initDocument("does-not-exist.xml") );
}


static void
testValidation()
{
    const std::string good = "<a><b x=\"1\"/></a>";
    const std::string bad  = "<a><c/></a>";

    XmlDocument d;
    d.setDTDFile(TestDtd);
    CHECK( d.readMemory(good.c_str(), good.size()) );
    CHECK( ! d.readMemory(bad.c_str(), bad.size()) );
    CHECK( d.getErrorStr() == "XmlDocument Error: XML failed DTD validation" );
    CHECK( d.getRootNode() == nullptr && ! d.documentIsValid() );

    XmlDocument f;
    f.setDTDFile(TestDtd);
    CHECK( ! f.readFile(InvalidXml) );
    CHECK( f.getErrorStr() == "XmlDocument Error: XML failed DTD validation" );

    XmlDocument m;
    m.setDTDFile("missing.dtd");
    CHECK( ! m.readMemory(good.c_str(), good.size()) );
    CHECK( m.getErrorStr().find("unable to parse DTD") != std::string::npos );
}


static void
testWriteAndCreate()
{
    XmlDocument empty;
    CHECK( ! empty.writeFile("never-written.xml") );
    CHECK( ! empty.getErrorStr().empty() );

    // create=true fails if the file already exists
    XmlDocument exists;
    CHECK( ! exists.initDocument(TestXml, true) );

    std::remove(CreatedXml);
    XmlDocument c;
    CHECK( c.initDocument(CreatedXml, true) );
    CHECK( c.getRootNode()->getNodeName() == DEFAULT_ROOT_TAGNAME );
    CHECK( c.getRootNode()->getAttr("Version") == DEFAULT_ROOT_VERSION );
    new XmlNode(c.getRootNode(), "child");
    CHECK( c.saveDocument() );

    XmlDocument rc(CreatedXml);
    CHECK( rc.getRootNode() && rc.getRootNode()->findNode("child") != nullptr );
    std::remove(CreatedXml);

    // memory documents have no file to save to
    XmlDocument m("<a/>", 4);
    CHECK( ! m.saveDocument() );
}


static void
testRootNode()
{
    // default constructed document + setRootNode is writable
    XmlDocument d;
    XmlNode   * r = new XmlNode(nullptr, "Root");
    r->setAttr("a", "1");
    new XmlNode(r, "Sub");

    CHECK( d.setRootNode(r) == nullptr );
    CHECK( d.documentIsValid() );
    CHECK( d.getRootNode() == r );
    CHECK( d.NodeToString(r) == "<Root a=\"1\"><Sub/></Root>" );
    CHECK( d.writeFile(RootedXml) );

    XmlDocument rd(RootedXml);
    CHECK( rd.getRootNode() && rd.getRootNode()->getAttr("a") == "1" );
    std::remove(RootedXml);

    // replacing the root, keeping the old one
    XmlNode * n   = new XmlNode(nullptr, "NewRoot");
    XmlNode * old = d.setRootNode(n, false);
    CHECK( old == r );
    CHECK( d.NodeToString(d.getRootNode()) == "<NewRoot/>" );
    delete old;

    CHECK( d.setRootNode(nullptr) == nullptr );

    // renaming the root element
    XmlDocument m("<a/>", 4);
    m.setRootTagName("zz");
    CHECK( m.NodeToString(m.getRootNode()) == "<zz/>" );

    CHECK( m.getRootNode()->isRootElement() );
    XmlNode * k = new XmlNode(m.getRootNode(), "k");
    CHECK( ! k->isRootElement() );
}


static void
testAttributes()
{
    XmlDocument d("<a k=\"v\" n=\"\"/>", 15);
    XmlNode   * a = d.getRootNode();

    CHECK( a->attrCount() == 2 );
    CHECK( a->hasAttr("k") && a->hasAttribute("n") && ! a->haveAttr("x") );
    CHECK( a->getAttr("k") == "v" );
    CHECK( a->getAttribute("missing").empty() );

    CHECK( ! a->addAttr("k", "other") );
    CHECK( a->addAttr("x", "1") );
    a->setAttr("k", "v2");
    CHECK( a->getAttr("k") == "v2" );
    CHECK( a->removeAttr("n") );
    CHECK( ! a->removeAttr("n") );
    CHECK( d.NodeToString(a) == "<a k=\"v2\" x=\"1\"/>" );

    CHECK( XmlNode::FromString<int>(a->getAttr("x")) == 1 );
    CHECK( XmlNode::FromString<int>("junk") == 0 );
}


static void
testTreeEdits()
{
    XmlDocument d("<r><a/><b/></r>", 15);
    XmlNode   * r = d.getRootNode();
    XmlNode   * a = r->findNode("a");
    XmlNode   * b = r->findNode("b");

    CHECK( r->children() == 2 && r->hasChildren() );
    CHECK( a->getParent() == r );
    CHECK( ! r->addNode(a) );
    CHECK( r->getErrorStr() == "Node already exists" );
    CHECK( ! b->addNode(a) );
    CHECK( b->getErrorStr() == "Node already has parent" );

    // attach a under b, relinking the libxml2 tree
    CHECK( r->removeNode(a) );
    CHECK( r->children() == 1 );
    CHECK( d.attachNode(b, a) );
    CHECK( a->getParent() == b );
    CHECK( d.NodeToString(r) == "<r><b><a/></b></r>" );

    // detach and free
    CHECK( b->removeNode(a) );
    CHECK( ! b->removeNode(a) );
    delete a;
    CHECK( d.NodeToString(r) == "<r><b/></r>" );

    CHECK( ! d.attachNode(nullptr, b) );
}


static void
testFind()
{
    const std::string xml =
        "<r><n/><n k=\"\"/><n k=\"v\"/><m k=\"1\"><m k=\"2\"/></m><x><y id=\"deep\"/></x></r>";

    XmlDocument d(xml.c_str(), xml.size());
    XmlNode   * r = d.getRootNode();

    CHECK( r->findNode("n") == r->getNodeList().front() );
    CHECK( r->findNode("nope") == nullptr );

    XmlNode * p = r->findNode("n", "k");
    CHECK( p && p->hasAttr("k") && p->getAttr("k").empty() );

    XmlNode * v = r->findNode("n", "k", "v");
    CHECK( v && v->getAttr("k") == "v" );
    CHECK( r->findNode("n", "nope") == nullptr );
    CHECK( r->findNode("n", "", "v") == nullptr );

    CHECK( r->findNodes("n").size() == 3 );
    CHECK( r->findNodes("n", "k").size() == 2 );
    CHECK( r->findNodes("y").empty() );

    // recursive search is pre-order: an ancestor wins over a descendant
    XmlNode * m = XmlNode::RecursiveFindNode(r, "m", "k");
    CHECK( m && m->getAttr("k") == "1" );
    m = XmlNode::RecursiveFindNode(r, "m", "k", "2");
    CHECK( m && m->getAttr("k") == "2" );
    CHECK( XmlNode::RecursiveFindNode(r, "y", "id", "deep") != nullptr );
    CHECK( XmlNode::RecursiveFindNode(r, "r") == r );
    CHECK( XmlNode::RecursiveFindNode(r, "zzz") == nullptr );
    CHECK( XmlNode::RecursiveFindNode(nullptr, "r") == nullptr );

    XmlDocument f(TestXml);
    XmlNode   * t = f.getRootNode()->findNode("tnmsd");
    CHECK( t != nullptr );
    CHECK( t->findNode("client", "name", "server_b") != nullptr );
    CHECK( t->findNode("client", "name")->getAttr("name") == "server_a" );
    CHECK( t->findNodes("client").size() == 2 );
}


static void
testContent()
{
    const std::string xml = "<a> hi <b/>there <![CDATA[ & more ]]>\n</a>";

    XmlDocument d(xml.c_str(), xml.size());
    XmlNode   * a = d.getRootNode();

    CHECK( a->getNodeContent().empty() );
    CHECK( a->getText() == "hi there  & more" );
    CHECK( a->findNode("b")->getText().empty() );
    CHECK( a->getNodeList().front()->getNodeType() == XML_TEXT_NODE );
    CHECK( a->getNodeList().front()->getNodeContent() == " hi " );

    // setNodeContent replaces children, is literal, and empty clears
    XmlDocument e("<a><b><c/><d/></b></a>", 22);
    XmlNode   * b = e.getRootNode()->findNode("b");

    CHECK( b->children() == 2 );
    b->setNodeContent("x < y & z");
    CHECK( b->children() == 1 );
    CHECK( b->getText() == "x < y & z" );
    CHECK( e.NodeToString(b) == "<b>x &lt; y &amp; z</b>" );
    b->setNodeContent("");
    CHECK( b->children() == 0 );
    CHECK( e.NodeToString(b) == "<b/>" );
    b->setNodeContent("again");
    CHECK( e.NodeToString(e.getRootNode()) == "<a><b>again</b></a>" );
}


static void
testKeepBlanks()
{
    XmlDocument k;
    CHECK( k.getKeepBlanks() );
    CHECK( k.initDocument(TestXml) );
    CHECK( k.getRootNode()->children() == 3 );

    XmlDocument n;
    n.setKeepBlanks(false);
    CHECK( ! n.getKeepBlanks() );
    CHECK( n.initDocument(TestXml) );
    CHECK( n.getRootNode()->children() == 1 );
    CHECK( n.getRootNode()->findNode("tnmsd")->children() == 3 );

    XmlDocument m;
    m.setKeepBlanks(false);
    CHECK( m.readMemory("<a>\n  <b/>\n</a>", 15) );
    CHECK( m.NodeToString(m.getRootNode()) == "<a><b/></a>" );
}


static void
testNodeFactory()
{
    XmlDocument d;
    d.setNodeFactory(new XmlDocNodeFactory(&d));
    CHECK( d.initDocument(TestXml) );
    CHECK( allDocNodes(d.getRootNode(), &d) );

    XmlDocNode * s = (XmlDocNode*) XmlNode::RecursiveFindNode(d.getRootNode(), "server");
    CHECK( s && s->getDocument() == &d && s->getXmlDocument() == &d );

    // re-walk after setNodeContent keeps the derived type
    d.getRootNode()->findNode("tnmsd")->setNodeContent("text");
    CHECK( allDocNodes(d.getRootNode(), &d) );

    // replacing the factory, and create=true uses the factory
    std::remove(CreatedXml);
    XmlDocument c;
    c.setNodeFactory(new XmlDocNodeFactory(&c));
    c.setNodeFactory(new XmlDocNodeFactory(&c));
    CHECK( c.initDocument(CreatedXml, true) );
    CHECK( allDocNodes(c.getRootNode(), &c) );
    std::remove(CreatedXml);
}


static void
testMisc()
{
    CHECK( std::string(XmlDocument::Version()) == "1.5.0" );
    CHECK( XmlDocument::IsReadable(TestXml) );
    CHECK( ! XmlDocument::IsReadable("does-not-exist.xml") );

    // type is ignored; only element nodes are created
    XmlNode * n = new XmlNode(nullptr, "e", XML_TEXT_NODE);
    CHECK( n->getNodeType() == XML_ELEMENT_NODE );
    CHECK( n->empty() && n->isRootElement() );
    delete n;

    // clearing one document does not disturb another live document
    XmlDocument a("<a><b x=\"1\"/></a>", 17);
    {
        XmlDocument b("<z/>", 4);
        b.clearDocument();
        CHECK( b.getRootNode() == nullptr && ! b.documentIsValid() );
    }
    CHECK( a.getRootNode()->findNode("b")->getAttr("x") == "1" );
    CHECK( a.readMemory("<q/>", 4) );
}

// ----------------------------------------------------------------------

int
main()
{
    struct { const char * name; void (*fn)(); } tests[] = {
        { "parsing",       testParsing },
        { "validation",    testValidation },
        { "write/create",  testWriteAndCreate },
        { "root node",     testRootNode },
        { "attributes",    testAttributes },
        { "tree edits",    testTreeEdits },
        { "find",          testFind },
        { "content",       testContent },
        { "keep blanks",   testKeepBlanks },
        { "node factory",  testNodeFactory },
        { "misc",          testMisc },
    };

    for ( auto & t : tests )
    {
        int before = Failures;
        t.fn();
        printf("%-14s %s\n", t.name, (Failures == before) ? "ok" : "FAILED");
    }

    XmlDocument::LibCleanup();

    printf("\n%d checks, %d failures\n", Checks, Failures);

    return( (Failures == 0) ? 0 : 1 );
}
