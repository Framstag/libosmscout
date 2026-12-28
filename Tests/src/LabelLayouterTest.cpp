#include <osmscoutmap/LabelLayouter.h>

#include <osmscout/projection/MercatorProjection.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <utility>
#include <vector>

using namespace osmscout;

namespace {
  struct TestGlyph {};
  struct TestLabel {};

  using TestLabelType = Label<TestGlyph, TestLabel>;

  class TestTextLayouter
  {
  public:
    // A single line, sized from the font size like a painter would: the label layouter checks
    // that every element stays inside the reach it derives from the text and the font size
    std::shared_ptr<TestLabelType> Layout(const Projection& projection,
                                          const MapParameter& parameter,
                                          const std::string& text,
                                          double fontSize,
                                          double /*objectWidth*/,
                                          bool /*enableWrapping*/,
                                          bool /*contourLabel*/)
    {
      auto   label=std::make_shared<TestLabelType>();
      double fontSizePixel=fontSize*projection.ConvertWidthToPixel(parameter.GetFontSize());

      label->text=text;
      label->fontSize=fontSize;
      label->width=static_cast<double>(text.size())*fontSizePixel*0.6;
      label->height=fontSizePixel*1.2;

      return label;
    }
  };

  using TestLayouter = LabelLayouter<TestGlyph, TestLabel, TestTextLayouter>;

  // A 14 x 14 icon followed by a text
  std::vector<LabelData> IconAndText()
  {
    LabelData icon;

    icon.type=LabelData::Icon;
    icon.iconWidth=14;
    icon.iconHeight=14;

    LabelData text;

    text.type=LabelData::Text;
    text.text="Label";
    text.fontSize=1.0;

    return {icon, text};
  }

  // A text followed by a 14 x 14 icon
  std::vector<LabelData> TextAndIcon()
  {
    auto labels=IconAndText();

    std::swap(labels[0], labels[1]);

    return labels;
  }

  std::vector<TestLayouter::LabelInstanceType::Element> RegisterAt(const Vertex2D& point,
                                                                   const std::vector<LabelData>& labels)
  {
    MercatorProjection projection;
    MapParameter       parameter;
    TestTextLayouter   textLayouter;
    TestLayouter       layouter(&textLayouter);

    projection.Set(GeoCoord(0.0, 0.0), Magnification(MagnificationLevel(17)), 96.0, 512, 512);

    layouter.RegisterLabel(projection, parameter, false, ObjectFileRef(), point, labels);

    REQUIRE(layouter.Labels().size()==1);

    return layouter.Labels().front().elements;
  }
}

TEST_CASE("Label elements are centred on the point, then stacked below each other")
{
  auto elements=RegisterAt(Vertex2D(100, 100), IconAndText());

  REQUIRE(elements.size()==2);
  REQUIRE(elements[0].y==93);  // icon centred on the point
  REQUIRE(elements[1].y==107); // text right below the icon
}

TEST_CASE("Label elements are stacked the same way for a point above the drawn area")
{
  // The icon ends above the drawn area, at y=-3. The text used to be centred on the point
  // again, over the icon, because a negative offset marked the first element of the stack.
  auto elements=RegisterAt(Vertex2D(100, -10), IconAndText());

  REQUIRE(elements.size()==2);
  REQUIRE(elements[0].y==-17);
  REQUIRE(elements[1].y==-3);
}

TEST_CASE("An icon below a text is centred on the point if it is the reference")
{
  auto labels=TextAndIcon();

  labels[1].refCenter=true;

  // The second point is above the drawn area: the stack is the same there
  for (double y : {100.0, -10.0}) {
    auto elements=RegisterAt(Vertex2D(100, y), labels);

    REQUIRE(elements.size()==2);
    REQUIRE(elements[1].x==93);
    REQUIRE(elements[1].y==Catch::Approx(y-7));                                       // icon centred on the point
    REQUIRE(elements[0].y+elements[0].label->height==Catch::Approx(elements[1].y));   // text right above the icon
  }
}

TEST_CASE("A text below an icon is centred on the point if it is the reference")
{
  auto labels=IconAndText();

  labels[1].refCenter=true;

  auto elements=RegisterAt(Vertex2D(100, 100), labels);

  REQUIRE(elements.size()==2);
  REQUIRE(elements[1].y+elements[1].label->height/2==Catch::Approx(100));
  REQUIRE(elements[0].y+14==Catch::Approx(elements[1].y));
}

TEST_CASE("The first element of a label is the reference by default")
{
  auto elements=RegisterAt(Vertex2D(100, 100), TextAndIcon());
  auto labels=TextAndIcon();

  labels[0].refCenter=true;

  auto referenced=RegisterAt(Vertex2D(100, 100), labels);

  REQUIRE(elements.size()==2);
  REQUIRE(referenced.size()==2);
  REQUIRE(elements[0].y+elements[0].label->height/2==Catch::Approx(100));

  for (size_t i=0; i<elements.size(); i++) {
    REQUIRE(elements[i].y==referenced[i].y);
  }
}
