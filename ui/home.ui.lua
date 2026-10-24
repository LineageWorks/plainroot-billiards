return {
  api_version = 1,
  navigation = {
    application_title = {
      message = "Billiards Manager",
      context = "Application title",
    },
    open_navigation = {
      message = "Open navigation",
      context = "Navigation accessibility label",
    },
    close_navigation = {
      message = "Close navigation",
      context = "Navigation accessibility label",
    },
    start_destination = "home",
    actions = {
      {
        action = "navigation_open_match",
        label = { message = "Open match", context = "Navigation action" },
        icon = "add",
      },
      {
        action = "application_about",
        label = { message = "About", context = "Navigation action" },
        icon = "info",
        destination = "home",
      },
    },
    destinations = {
      {
        id = 1,
        route_id = "home",
        label = { message = "Home", context = "Navigation destination" },
        icon = "home",
        page = "home",
      },
      {
        id = 2,
        route_id = "league",
        label = { message = "League", context = "Navigation destination" },
        icon = "check",
        tabs = {
          {
            page = "league_setup",
            label = { message = "Setup", context = "League tab" },
          },
          {
            page = "league_matches",
            label = { message = "Matches", context = "League tab" },
          },
          {
            page = "league_standings",
            label = { message = "Standings", context = "League tab" },
          },
        },
      },
      {
        id = 3,
        route_id = "tournament",
        label = { message = "Tournament", context = "Navigation destination" },
        icon = "favorite",
        tabs = {
          {
            page = "tournament_setup",
            label = { message = "Setup", context = "Tournament tab" },
          },
          {
            page = "tournament_bracket",
            label = { message = "Bracket", context = "Tournament tab" },
          },
        },
      },
      {
        id = 4,
        route_id = "open_match",
        label = { message = "Open match", context = "Navigation destination" },
        icon = "add",
        page = "open_match",
      },
    },
  },
  dialogs = {
    about = {
      type = "padding",
      padding = 24,
      children = {
        {
          type = "column",
          spacing = 16,
          children = {
            {
              type = "label",
              text = { message = "Billiards Manager", context = "Application title" },
              typography = "headline_small",
            },
            {
              type = "paragraph",
              text = {
                message = "Quick matches, leagues and tournaments, in one place.",
                context = "Home introduction",
              },
            },
            {
              type = "button",
              text = { message = "Close", context = "Dialog action" },
              action = "application_close_about",
              style = "text",
            },
          },
        },
      },
    },
  },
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
              message = "Quick matches, leagues and tournaments, in one place.",
              context = "Home introduction",
            },
          },
          {
            type = "adaptive_grid",
            min_column_width = 280,
            max_columns = 3,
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
                        destination = "league",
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
                        destination = "tournament",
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
                        text = { message = "Open match", context = "Open match destination" },
                        typography = "title_large",
                      },
                      {
                        type = "paragraph",
                        text = {
                          message = "One-on-one play with no rack limit.",
                          context = "Open match description",
                        },
                      },
                      {
                        type = "button",
                        text = { message = "Start open match", context = "Open match action" },
                        destination = "open_match",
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
