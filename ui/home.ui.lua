return {
  api_version = 1,
  root = {
    type = "padding",
    padding = 16,
    children = {
      {
        type = "column",
        spacing = 24,
        children = {
          {
            type = "paragraph",
            text = {
              message = "Leagues and tournaments, in one place.",
              context = "Home introduction",
            },
          },
          {
            type = "column",
            spacing = 16,
            children = {
              {
                type = "padding",
                padding = 16,
                classes = "destination-card",
                children = {
                  {
                    type = "column",
                    spacing = 8,
                    children = {
                      {
                        type = "label",
                        text = { message = "League", context = "League destination" },
                        typography = "title_large",
                      },
                      {
                        type = "paragraph",
                        text = {
                          message = "Schedule and standings.",
                          context = "League destination description",
                        },
                      },
                      {
                        type = "button",
                        text = { message = "Open league", context = "Home action" },
                        action = "home.open_league",
                        style = "tonal",
                      },
                    },
                  },
                },
              },
              {
                type = "padding",
                padding = 16,
                classes = "destination-card",
                children = {
                  {
                    type = "column",
                    spacing = 8,
                    children = {
                      {
                        type = "label",
                        text = { message = "Tournament", context = "Tournament destination" },
                        typography = "title_large",
                      },
                      {
                        type = "paragraph",
                        text = {
                          message = "Knockout bracket.",
                          context = "Tournament destination description",
                        },
                      },
                      {
                        type = "button",
                        text = { message = "Open tournament", context = "Home action" },
                        action = "home.open_tournament",
                        style = "tonal",
                      },
                    },
                  },
                },
              },
            },
          },
        },
      },
    },
  },
}
