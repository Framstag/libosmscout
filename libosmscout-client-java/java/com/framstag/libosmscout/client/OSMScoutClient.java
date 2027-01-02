package com.framstag.libosmscout.client;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

/**
 * Client object for libosmscout.
 *
 * An instance is created via {@link OSMScoutClientBuilder}.
 * Call {@link #close()} to release native resources when done.
 */
@SuppressWarnings("restricted")
public class OSMScoutClient {

    static {
        System.loadLibrary("osmscout_client_java");
    }

    /** Native handle referencing the C++ ClientData object. */
    private long nativeHandle;

    /** Package-private constructor, called from JNI. */
    OSMScoutClient() {
    }

    /**
     * Open a map database directory.
     *
     * @param path absolute filesystem path to a directory containing .osmscout map data
     * @return true if the path was registered successfully, false on failure
     */
    public native boolean openDatabase(String path);

    /**
     * Open a whole list of map database directories as one operation.
     * <p>
     * Each {@code openDatabase} call closes and reopens every open database on
     * the database thread, so registering K directories one by one costs K full
     * database-set changes for one logical set. A caller that already has the
     * list must hand it over here: one call, one set change, one publication to
     * the database thread. Concurrent calls from several threads are safe.
     *
     * @param paths filesystem paths to the map database directories
     * @return index-aligned with {@code paths}: true when that directory is part
     *         of the registered set afterwards. An element that is null or
     *         unreadable is false; a null or empty array returns an empty array.
     */
    public native boolean[] openDatabases(String[] paths);

    /**
     * Close the database and release all native C++ resources.
     *
     * @return true if resources were released, false if not initialised
     */
    public native boolean close();

    /**
     * Check if the client is fully initialised with native resources.
     *
     * @return true if initialised, false otherwise
     */
    public native boolean isInitialized();

    /**
     * Returns the configured stylesheet directory.
     *
     * @return absolute or relative path to the directory containing {@code *.oss}
     *         stylesheet files, or {@code "stylesheets"} when unset
     */
    public native String getStyleSheetDirectory();

    /**
     * Returns the currently active stylesheet file name.
     *
     * A stylesheet that failed to load is never reported as active: the last
     * stylesheet that loaded successfully is returned, and the configured
     * stylesheet only while nothing has loaded yet.
     *
     * @return file name (e.g. {@code "standard.oss"}), or {@code "standard.oss"}
     *         by default
     */
    public native String getActiveStyleSheet();

    /**
     * Whether the last stylesheet load attempt succeeded.
     *
     * Covers every load path — the initial load, {@link #loadStyleSheet(String)},
     * {@link #setStyleSheetFlag(String, boolean)}, the basemap stylesheet and a
     * stylesheet refresh. When it returns {@code false} the previously active
     * style is still in effect and the parse errors are available through the
     * client's style error channel.
     *
     * @return true when the last stylesheet load succeeded
     */
    public native boolean wasLastStyleLoadSuccessful();

    /**
     * Switches the active map style by name and redraws with it.
     * <p>
     * The name is the stylesheet file name without the {@code .oss} extension
     * (e.g. {@code "cycle"}). The stylesheet is loaded on the native database
     * thread; this call blocks until the load has completed. When the load
     * fails (unknown name, unreadable or unparsable file) the previously
     * active style is restored and {@code false} is returned. A failed load is
     * reported by {@link #wasLastStyleLoadSuccessful()}.
     *
     * @param name style name, or file name including {@code .oss}
     * @return true if the style was loaded, false on failure
     */
    public native boolean loadStyleSheet(String name);

    /**
     * Set the language of the descriptions this client reports for the type of a found object.
     *
     * <p>Results of {@code searchLocations} and {@code searchPOIs} carry the description of
     * their object type in this language when the database carries one. When the database does
     * not carry that language, the English description answers; when the type carries no
     * description at all, the description of the result is empty and the caller shows the
     * technical type name (e.g. {@code amenity_bank}) instead.
     *
     * <p>The language can also be set when the client is built
     * ({@link OSMScoutClientBuilder#withDescriptionLanguage(String)}); this method changes it on a
     * running client. The next search reports descriptions in the new language.
     *
     * @param languageCode language code of the description, e.g. {@code "de"} or {@code "en"}
     */
    public native void setDescriptionLanguage(String languageCode);

    /**
     * Enables or disables a stylesheet flag (e.g. {@code "daylight"}) and
     * reloads the active stylesheet with the flag applied.
     *
     * @param key   flag name
     * @param value flag state
     */
    public native void setStyleSheetFlag(String key, boolean value);

    /**
     * Sets the directory the basemap database is loaded from, replacing the one
     * configured through
     * {@link OSMScoutClientBuilder#withBasemapLookupDirectory(String)}.
     * <p>
     * An empty directory unloads the basemap. The basemap is reloaded on the
     * native database thread, so a basemap downloaded or removed while the
     * application runs takes effect without a restart; this call returns
     * without waiting for that reload to finish. Whether a basemap is drawn
     * afterwards is observable from {@link #render(int, int, double, double,
     * double, double, double)} and from {@link #wasLastStyleLoadSuccessful()}.
     *
     * @param directory path to the basemap OSMScout data, or an empty value to
     *                  unload the basemap
     */
    public native void setBasemapLookupDirectory(String directory);

    /**
     * Configures the capacity of the tile data caches that the map service of
     * each database keeps (regional databases and basemap).
     * <p>
     * The value is applied to every open database before tile data is loaded
     * for the next render, so it also covers a database that opens later (a map
     * scan or a basemap reload). Idempotent; a non-positive value keeps the
     * library default.
     *
     * @param cacheSize cache capacity, or a non-positive value for the library
     *                  default
     */
    public native void setNativeDataCacheSize(int cacheSize);

    /**
     * Select which of a map style entry's two renderings is drawn when the
     * active stylesheet carries both a raster icon name and a vector symbol
     * for the same object.
     * <p>
     * Off by default: the raster icon keeps its precedence and the symbol
     * stays the fallback. The value is stored natively and read when the next
     * frame's render parameters are built, so it takes effect without a
     * stylesheet reload.
     *
     * @param preferSymbolIcons true draws the symbol of such an entry, false
     *                          keeps the raster icon in precedence
     */
    public native void setPreferSymbolIcons(boolean preferSymbolIcons);

    /**
     * Returns the names of all available map styles.
     * <p>
     * Styles are derived from the top-level {@code *.oss} files in the
     * stylesheet directory; the name is the file name without the {@code .oss}
     * extension. The result is sorted alphabetically.
     *
     * @return sorted style names, or an empty list when no stylesheet files
     *         exist or the directory cannot be read
     */
    public List<String> getAvailableStyleSheets() {
        String directory = getStyleSheetDirectory();
        if (directory == null || directory.isEmpty()) {
            return List.of();
        }
        Path dir = Path.of(directory);
        if (!Files.isDirectory(dir)) {
            return List.of();
        }
        List<String> styles = new ArrayList<>();
        try (var stream = Files.list(dir)) {
            stream
                .filter(Files::isRegularFile)
                .map(p -> p.getFileName().toString())
                .filter(name -> name.endsWith(".oss"))
                .map(name -> name.substring(0, name.length() - 4))
                .sorted()
                .forEach(styles::add);
        } catch (IOException e) {
            return List.of();
        }
        return styles;
    }

    /**
     * Render the current map view to an ARGB pixel array.
     * <p>
     * Uses the Cairo backend to render the map at the given position and zoom level.
     * The returned array has length {@code width * height}, each int is ARGB format
     * (0xAARRGGBB).
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param dpi          physical DPI of the display the frame is rendered for; {@code Double.NaN}
     *                     or a non-positive value renders with the DPI configured on the client
     * @return int[] ARGB pixel data, or null if not initialised or invalid params
     */
    public native int[] render(int width, int height,
                               double lat, double lon,
                               double angle,
                               double magnification,
                               double dpi);

    /**
     * Render the current map view to an ARGB pixel array.
     * <p>
     * Convenience overload that renders with the DPI configured on the client.
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @return int[] ARGB pixel data, or null if not initialised or invalid params
     */
    public int[] render(int width, int height,
                        double lat, double lon,
                        double angle,
                        double magnification) {
        return render(width, height, lat, lon, angle, magnification, Double.NaN);
    }

    /**
     * Sentinel for "no default admin region" — pass to
     * {@link #searchLocations(String, int, long, long)} for an unconstrained search.
     */
    public static final long NO_ADMIN_REGION = 0L;

    /**
     * Search slots: one per search surface, so a supersede or a cancel stops exactly the
     * request it names and nothing another surface is running. The same names are the
     * registry's slot keys (search_breaker.h, spec `search-cancellation`).
     */
    public static final String SEARCH_SLOT_PLACES = "places";
    public static final String SEARCH_SLOT_POI = "poi";
    public static final String SEARCH_SLOT_ROUTE = "route";
    public static final String SEARCH_SLOT_CAR = "car";

    /**
     * Search for locations matching a free-text query.
     * <p>
     * Uses the core {@code LocationService::SearchForLocationByString()} to find
     * admin regions, locations, POIs, and addresses matching the query, and the
     * text search index for free-text hits on named objects.
     * Results are sorted by relevance (type priority, distance, match quality).
     *
     * @param query free-text search string (e.g. "Berlin", "Dortmund Hbf")
     * @param limit maximum number of results to return
     * @param adminRegionHandle handle of a resolved admin region (see
     *        {@link #resolveAdminRegion(double, double)}) used as default region
     *        fallback for incomplete queries, or {@link #NO_ADMIN_REGION} for an
     *        unconstrained search
     * @param generation the request's generation, from {@link #beginSearch(String)}; every
     *        abort check inside the search asks it, so a supersede or a cancel stops the
     *        search at its next check
     * @return array of matching LocationEntry objects, or empty array if none found
     */
    public native LocationEntry[] searchLocations(String query, int limit, long adminRegionHandle,
                                                  long generation);

    /**
     * Search for locations matching a free-text query with a region-name default region.
     * <p>
     * Uses the core {@code LocationService::SearchForLocationByString()} to find
     * admin regions, locations, POIs, and addresses matching the query, and the
     * text search index for free-text hits on named objects.
     *
     * @param query         free-text search string (e.g. "Berlin", "Dortmund Hbf")
     * @param limit         maximum number of results to return
     * @param defaultRegion optional region name to scope the search, or null
     * @param generation    the request's generation, from {@link #beginSearch(String)}
     * @return array of matching LocationEntry objects, or empty array if none found
     */
    public native LocationEntry[] searchLocations(String query, int limit, String defaultRegion,
                                                  long generation);

    /**
     * Search for locations matching a free-text query without region context.
     * <p>
     * Convenience path for a caller that does not manage the request itself: it begins a
     * request for the place slot, runs the search with it and ends it, so a previous
     * search of that slot is superseded and a later one is not blocked. A caller that has
     * to be able to cancel a running search begins its own request with
     * {@link #beginSearch(String)} and uses the generation-carrying overload.
     *
     * @param query free-text search string
     * @param limit maximum number of results to return
     * @return array of matching LocationEntry objects, or empty array if none found
     */
    public LocationEntry[] searchLocations(String query, int limit) {
        return searchLocations(query, limit, null);
    }

    /**
     * Convenience overload of {@link #searchLocations(String, int, String, long)} that
     * begins and ends the place slot's request itself (see the two-argument overload).
     */
    public LocationEntry[] searchLocations(String query, int limit, String defaultRegion) {
        final long generation = beginSearch(SEARCH_SLOT_PLACES);

        try {
            return searchLocations(query, limit, defaultRegion, generation);
        } finally {
            cancelSearch(generation);
        }
    }

    /**
     * Begins a search request for a slot and returns its generation.
     * <p>
     * Beginning a request supersedes the slot's previous one, which stops at its next
     * abort check. The generation identifies the request for every call that belongs to
     * it and for {@link #cancelSearch(long)}.
     *
     * @param slot one of the {@code SEARCH_SLOT_*} constants
     * @return the request's generation, or 0 when the client is not usable
     */
    public native long beginSearch(String slot);

    /**
     * Cancels the request with this generation and reports whether that request was live.
     * <p>
     * {@code false} means a newer request of its slot had already replaced it, or it had
     * ended, so nothing was aborted — which is what makes a cancellation that arrives
     * late harmless.
     *
     * @param generation generation returned by {@link #beginSearch(String)}
     * @return true when the request was still running and is now cancelled
     */
    public native boolean cancelSearch(long generation);

    /**
     * Search for POIs of the given OSM types within a radius around a coordinate.
     * <p>
     * Resolves the type names against the loaded databases' type configs and
     * calls the native POI service ({@code POIService::GetPOIsInRadius}).
     * Results are sorted by distance from the search center (nearest first).
     *
     * @param typeNames    OSM type names (e.g. "tourism_hotel", "shop")
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param radiusMeters search radius in meters
     * @param limit        maximum number of results to return
     * @param generation   the request's generation, from {@link #beginSearch(String)}
     * @return array of matching PoiEntry objects, or empty array if none found
     */
    public native PoiEntry[] searchPOIsByTypes(String[] typeNames,
                                               double lat,
                                               double lon,
                                               double radiusMeters,
                                               int limit,
                                               long generation);

    /**
     * Search for POIs of the given category within a radius around a coordinate.
     * <p>
     * Resolves the category to its hardcoded OSM type names via
     * {@link PoiCategories} and delegates to
     * {@link #searchPOIsByTypes(String[], double, double, double, int, long)}, beginning
     * and ending the POI slot's request itself.
     *
     * @param category     category id (see {@link PoiCategories#HOTELS},
     *                     {@link PoiCategories#RESTAURANTS}, {@link PoiCategories#GROCERY})
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param radiusMeters search radius in meters
     * @param limit        maximum number of results to return
     * @return array of matching PoiEntry objects, or empty array if none found
     */
    public PoiEntry[] searchPOIs(String category,
                                 double lat,
                                 double lon,
                                 double radiusMeters,
                                 int limit) {
        String[] typeNames = PoiCategories.getTypeNames(category);
        if (typeNames == null || typeNames.length == 0 || radiusMeters <= 0) {
            return new PoiEntry[0];
        }

        final long generation = beginSearch(SEARCH_SLOT_POI);

        try {
            return searchPOIsByTypes(typeNames, lat, lon, radiusMeters, limit, generation);
        } finally {
            cancelSearch(generation);
        }
    }

    /**
     * Get the name of the admin region containing the given coordinate.
     * <p>
     * Reverse lookup via {@code LocationDescriptionService::ReverseLookupRegion}.
     * Used to scope location searches to the current map region.
     *
     * @param lat latitude in degrees
     * @param lon longitude in degrees
     * @return admin region name, or null if no region found
     */
    public native String getRegion(double lat, double lon);

    /**
     * Resolve the admin region containing the given coordinate.
     * <p>
     * Walks the location index region hierarchy and returns an opaque handle to
     * the deepest admin region whose boundary contains the coordinate, or 0 if
     * no region is found (or the database is not initialised). The returned
     * handle SHALL be released with {@link #releaseAdminRegion(long)} when no
     * longer needed.
     *
     * @param lat latitude in degrees
     * @param lon longitude in degrees
     * @return opaque admin region handle, or 0 if none found
     */
    public native long resolveAdminRegion(double lat, double lon);

    /**
     * Release a previously resolved admin region handle.
     *
     * @param handle handle returned by {@link #resolveAdminRegion(double, double)}
     */
    public native void releaseAdminRegion(long handle);

    /**
     * Get the name of a previously resolved admin region.
     *
     * @param handle handle returned by {@link #resolveAdminRegion(double, double)}
     * @return region name, or null if the handle is unknown
     */
    public native String getAdminRegionName(long handle);

    /**
     * Get the name of the search scope region of a previously resolved admin
     * region.
     * <p>
     * The scope widens from the resolved region to the highest ancestor that is
     * still at or finer than a fixed admin level cap, because libosmscout's
     * region search is recursive: one search scoped to that ancestor covers it
     * and all of its subregions, so a city district scopes the search to the
     * region containing it *and* its neighbours. When the region has no parent,
     * or every ancestor is coarser than the cap, the scope is the region
     * itself.
     *
     * @param handle handle returned by {@link #resolveAdminRegion(double, double)}
     * @return scope region name, or null if the handle is unknown
     */
    public native String getAdminRegionScopeName(long handle);

    /**
     * Get a structured description of the most reasonable visible object
     * at the given geographic coordinate.
     * <p>
     * Queries objects in a small bounding box around the coordinate,
     * ranks them by (has description data, visible at zoom, proximity),
     * and returns a structured {@link ObjectDescription} for the best match.
     *
     * @param lat latitude in degrees
     * @param lon longitude in degrees
     * @param magnification current map magnification (zoom level)
     * @return ObjectDescription with entries, or empty description if no object found
     */
    public native ObjectDescription getDescription(double lat, double lon, int magnification);

    /**
     * Get the bounding box of the most reasonable visible object
     * at the given geographic coordinate.
     * <p>
     * Queries objects in a small bounding box around the coordinate,
     * ranks them by (has description data, visible at zoom, proximity),
     * and returns the bounding box of the best match.
     *
     * @param lat latitude in degrees
     * @param lon longitude in degrees
     * @param magnification current map magnification (zoom level)
     * @return double[]{minLat, maxLat, minLon, maxLon} for area/way objects,
     *         or null if the best match is a node or no object found
     */
    public native double[] getObjectBoundingBox(double lat, double lon, int magnification);

    /**
     * Get a list of structured descriptions of all reasonable visible objects
     * at the given geographic coordinate.
     * <p>
     * Queries objects in a small bounding box around the coordinate, ranks
     * them by (has description data, visible at the given magnification,
     * proximity), and returns one {@link ObjectDescription} per ranked
     * candidate, each carrying its object identity (ref type, type name,
     * file offset).
     *
     * @param lat          latitude in degrees
     * @param lon          longitude in degrees
     * @param magnification current map magnification (0 = world, higher = more zoomed in)
     * @return ranked list of candidate descriptions, or empty list if no object found
     */
    public native List<ObjectDescription> getDescriptionCandidates(double lat, double lon, int magnification);

    /**
     * Bearing-aware road lookup: resolve the road the vehicle is actually
     * driving on at the given coordinate, preferring ways whose direction
     * at the nearest point matches the vehicle bearing over nearer ways
     * with a mismatched direction (e.g. a side street).
     *
     * @param lat     latitude in degrees
     * @param lon     longitude in degrees
     * @param bearing vehicle bearing in degrees, or NaN when unknown
     * @return the resolved road (name, ref, type, max speed), or null when
     *         no way is found within the lookup radius
     */
    public native RoadInfo getRoadAt(double lat, double lon, double bearing);

    /**
     * Calculate a route between two coordinates asynchronously with a routing profile.
     * <p>
     * Like {@link #calculateRouteAsync(double, double, double, double, RouteCallback)}
     * but accepts a {@link RoutingProfile} to specify vehicle type and avoid flags.
     *
     * @param startLat  start latitude in degrees
     * @param startLon  start longitude in degrees
     * @param destLat   destination latitude in degrees
     * @param destLon   destination longitude in degrees
     * @param profile   routing profile (vehicle type, avoid flags)
     * @param callback  callback for progress, success, error, and cancel events
     */
    public void calculateRouteAsync(double startLat, double startLon,
                                   double destLat, double destLon,
                                   RoutingProfile profile,
                                   RouteCallback callback) {
        calculateRouteWithObjectsAsync(startLat, startLon, 0, null,
                                       destLat, destLon, 0, null,
                                       profile, callback);
    }

    /**
     * Calculate a route between two coordinates asynchronously.
     * <p>
     * Starts route calculation on a background thread. Progress, success,
     * error, and cancel events are reported via the {@link RouteCallback}.
     * The callback methods are invoked from the native thread — marshal to
     * the UI thread if needed.
     * <p>
     * Only one route calculation may be active at a time. Call
     * {@link #cancelRoute()} to abort an in-progress calculation.
     *
     * @param startLat  start latitude in degrees
     * @param startLon  start longitude in degrees
     * @param destLat   destination latitude in degrees
     * @param destLon   destination longitude in degrees
     * @param callback  callback for progress, success, error, and cancel events
     */
    public native void calculateRouteAsync(double startLat, double startLon,
                                           double destLat, double destLon,
                                           RouteCallback callback);

    /**
     * Calculate a route between two locations with object references and a routing profile.
     * <p>
     * Like {@link #calculateRouteWithObjectsAsync(double, double, long, String, double, double, long, String, RouteCallback)}
     * but accepts a {@link RoutingProfile} to specify vehicle type and avoid flags.
     *
     * @param startLat        start latitude
     * @param startLon        start longitude
     * @param startObjOffset  object file offset from LocationEntry, or 0
     * @param startObjType    object type string ("node"/"way"/"area") or null
     * @param destLat         destination latitude
     * @param destLon         destination longitude
     * @param destObjOffset   object file offset from LocationEntry, or 0
     * @param destObjType     object type string or null
     * @param profile         routing profile (vehicle type, avoid flags)
     * @param callback        callback for progress, success, error, cancel
     */
    public void calculateRouteWithObjectsAsync(double startLat, double startLon,
                                                long startObjOffset, String startObjType,
                                                double destLat, double destLon,
                                                long destObjOffset, String destObjType,
                                                RoutingProfile profile,
                                                RouteCallback callback) {
        calculateRouteWithObjectsWithProfile(startLat, startLon,
            startObjOffset, startObjType,
            destLat, destLon,
            destObjOffset, destObjType,
            profile, callback);
    }

    /**
     * Native implementation for route calculation with object references and profile.
     *
     * @param startLat        start latitude
     * @param startLon        start longitude
     * @param startObjOffset  object file offset from LocationEntry, or 0
     * @param startObjType    object type string ("node"/"way"/"area") or null
     * @param destLat         destination latitude
     * @param destLon         destination longitude
     * @param destObjOffset   object file offset from LocationEntry, or 0
     * @param destObjType     object type string or null
     * @param profile         routing profile (vehicle type, avoid flags)
     * @param callback        callback for progress, success, error, cancel
     */
    native void calculateRouteWithObjectsWithProfile(double startLat, double startLon,
                                                      long startObjOffset, String startObjType,
                                                      double destLat, double destLon,
                                                      long destObjOffset, String destObjType,
                                                      RoutingProfile profile,
                                                      RouteCallback callback);

    /**
     * Calculate a route between two locations with object references.
     * <p>
     * Like {@link #calculateRouteAsync(double, double, double, double, RouteCallback)}
     * but also accepts object file offsets from location search results.
     * The routing engine first tries to find routable nodes via the object
     * references (e.g. the road a building is on), falling back to coordinate
     * search if that fails.
     *
     * @param startLat        start latitude
     * @param startLon        start longitude
     * @param startObjOffset  object file offset from LocationEntry, or 0
     * @param startObjType    object type string ("node"/"way"/"area") or null
     * @param destLat         destination latitude
     * @param destLon         destination longitude
     * @param destObjOffset   object file offset from LocationEntry, or 0
     * @param destObjType     object type string or null
     * @param callback        callback for progress, success, error, cancel
     */
    public native void calculateRouteWithObjectsAsync(double startLat, double startLon,
                                                       long startObjOffset, String startObjType,
                                                       double destLat, double destLon,
                                                       long destObjOffset, String destObjType,
                                                       RouteCallback callback);

    /**
     * Cancel an in-progress route calculation.
     * <p>
     * Sets a {@code Breaker} flag checked by the routing algorithm.
     * The {@link RouteCallback#onCancel()} method will be invoked
     * when cancellation completes.
     */
    public native void cancelRoute();

    /**
     * Start a live navigation session for the route identified by
     * {@link RouteEntry#routeHandle} with the given vehicle type.
     * <p>
     * Delegates to {@link #startNavigationWithVehicle(long, Vehicle, NavigationListener)}.
     *
     * @param routeHandle opaque handle from the last successful route calculation
     * @param vehicle     vehicle type for navigation (affects DataAgent filtering)
     * @param listener    callback receiver for navigation events
     * @return a {@link NavigationController} on success, or null if the handle is invalid
     */
    public NavigationController startNavigation(long routeHandle,
                                                Vehicle vehicle,
                                                NavigationListener listener) {
        return startNavigationWithVehicle(routeHandle, vehicle, listener);
    }

    /**
     * Native implementation for startNavigation with vehicle type.
     *
     * @param routeHandle opaque handle from the last successful route calculation
     * @param vehicle     vehicle type for navigation (affects DataAgent filtering)
     * @param listener    callback receiver for navigation events
     * @return a {@link NavigationController} on success, or null if the handle is invalid
     */
    native NavigationController startNavigationWithVehicle(long routeHandle,
                                                           Vehicle vehicle,
                                                           NavigationListener listener);

    /**
     * Start a live navigation session for the route identified by
     * {@link RouteEntry#routeHandle} with default car vehicle.
     *
     * @param routeHandle opaque handle from the last successful route calculation
     * @param listener    callback receiver for navigation events
     * @return a {@link NavigationController} on success, or null if the handle is invalid
     */
    public native NavigationController startNavigation(long routeHandle,
                                                       NavigationListener listener);

    /**
     * Import the first track from a GPX file.
     * <p>
     * Uses the libosmscout-gpx library to parse the file and returns the points
     * of the first track (all segments concatenated). Returns an empty array if the
     * file cannot be read, contains no tracks, or GPX support is not compiled in.
     *
     * @param filePath absolute filesystem path to a GPX file
     * @return array of {@link TrackPoint} objects, or empty array on error
     */
    public native TrackPoint[] importGpxTrack(String filePath);

    /**
     * Render the current map view to an ARGB pixel array, with optional route,
     * track, and POI marker overlays.
     * <p>
     * Same as {@link #render(int, int, double, double, double, double, double)} but also draws a route
     * polyline, an imported track polyline, start/end markers, favorite markers, and
     * a selected-search marker on the map. The route, track, and favorite waypoints are
     * passed as parallel arrays of latitudes and longitudes. The selected search
     * coordinate uses {@code Double.NaN} for latitude to mean "no selection".
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param dpi          physical DPI of the display the frame is rendered for; {@code Double.NaN}
     *                     or a non-positive value renders with the DPI configured on the client
     * @param routeLats    array of route waypoint latitudes, or null for no route
     * @param routeLons    array of route waypoint longitudes, or null for no route
     * @param favoriteLats array of favorite latitudes, or null for no favorites
     * @param favoriteLons array of favorite longitudes, or null for no favorites
     * @param searchSelLat latitude of the selected search result, or {@code Double.NaN}
     * @param searchSelLon longitude of the selected search result, ignored when no selection
     * @param trackLats        array of imported track latitudes, or null for no track
     * @param trackLons        array of imported track longitudes, or null for no track
     * @return int[] ARGB pixel data, or null if not initialised or invalid params
     */
    public native int[] renderWithRouteAndPois(int width, int height,
                                               double lat, double lon,
                                               double angle,
                                               double magnification,
                                               double dpi,
                                               double[] routeLats,
                                               double[] routeLons,
                                               double[] favoriteLats,
                                               double[] favoriteLons,
                                               double searchSelLat,
                                               double searchSelLon,
                                               double[] trackLats,
                                               double[] trackLons,
                                               int routeColor);

    /**
     * Render the current map view directly into pixel storage the caller owns, with
     * optional route, track, and POI marker overlays.
     * <p>
     * Runs the same rendering as
     * {@link #renderWithRouteAndPois(int, int, double, double, double, double, double, double[], double[], double[], double[], double, double, double[], double[], int)}
     * but writes the frame into {@code pixels} instead of allocating and returning an
     * {@code int[]}, so the bridge allocates no frame-sized storage of its own on this
     * path. Use this when the destination already owns its pixels — for example a
     * reused Android bitmap buffer.
     * <p>
     * {@code pixels} must be a <b>direct</b> {@link ByteBuffer} (as returned by
     * {@link ByteBuffer#allocateDirect(int)}) with a capacity of at least
     * {@code width * height * 4} bytes; a non-direct or too small buffer is rejected and
     * nothing is written. The frame is written as four bytes per pixel, {@code R, G, B, A} — the
     * byte order a bitmap's own storage uses (the little-endian word {@code 0xAABBGGRR},
     * e.g. an {@code ARGB_8888} bitmap read with {@code Bitmap.copyPixelsFromBuffer}).
     * This is <b>not</b> the {@code 0xAARRGGBB} word layout the allocating entry point
     * returns; each destination gets the layout it reads. Pixels the style leaves
     * unpainted are opaque black.
     * <p>
     * The buffer belongs to the caller: the bridge writes it only while this call runs
     * and keeps no reference to it afterwards, so the caller may release, reuse or
     * display it once the call returns. The bridge does not guard the storage against
     * concurrent use, so one buffer must not serve two renders at once.
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param dpi          physical DPI of the display the frame is rendered for; {@code Double.NaN}
     *                     or a non-positive value renders with the DPI configured on the client
     * @param routeLats    array of route waypoint latitudes, or null for no route
     * @param routeLons    array of route waypoint longitudes, or null for no route
     * @param favoriteLats array of favorite latitudes, or null for no favorites
     * @param favoriteLons array of favorite longitudes, or null for no favorites
     * @param searchSelLat latitude of the selected search result, or {@code Double.NaN}
     * @param searchSelLon longitude of the selected search result, ignored when no selection
     * @param trackLats        array of imported track latitudes, or null for no track
     * @param trackLons        array of imported track longitudes, or null for no track
     * @param pixels       direct buffer of at least {@code width * height * 4} bytes that
     *                     receives the frame as {@code R, G, B, A} bytes per pixel
     * @return true if a frame was written, false for an unusable request (not initialised,
     *         invalid viewport or magnification, or a missing, non-direct or too small buffer)
     */
    public native boolean renderInto(int width, int height,
                                     double lat, double lon,
                                     double angle,
                                     double magnification,
                                     double dpi,
                                     double[] routeLats,
                                     double[] routeLons,
                                     double[] favoriteLats,
                                     double[] favoriteLons,
                                     double searchSelLat,
                                     double searchSelLon,
                                     double[] trackLats,
                                     double[] trackLons,
                                     int routeColor,
                                     ByteBuffer pixels);

    /**
     * Render the current map view to an ARGB pixel array, with optional route,
     * track, and POI marker overlays.
     * <p>
     * Convenience overload that renders with the DPI configured on the client.
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param routeLats    array of route waypoint latitudes, or null for no route
     * @param routeLons    array of route waypoint longitudes, or null for no route
     * @param favoriteLats array of favorite latitudes, or null for no favorites
     * @param favoriteLons array of favorite longitudes, or null for no favorites
     * @param searchSelLat latitude of the selected search result, or {@code Double.NaN}
     * @param searchSelLon longitude of the selected search result, ignored when no selection
     * @param trackLats        array of imported track latitudes, or null for no track
     * @param trackLons        array of imported track longitudes, or null for no track
     * @return int[] ARGB pixel data, or null if not initialised or invalid params
     */
    public int[] renderWithRouteAndPois(int width, int height,
                                        double lat, double lon,
                                        double angle,
                                        double magnification,
                                        double[] routeLats,
                                        double[] routeLons,
                                        double[] favoriteLats,
                                        double[] favoriteLons,
                                        double searchSelLat,
                                        double searchSelLon,
                                        double[] trackLats,
                                        double[] trackLons) {
        return renderWithRouteAndPois(width, height, lat, lon, angle, magnification, Double.NaN,
                                      routeLats, routeLons, favoriteLats, favoriteLons,
                                      searchSelLat, searchSelLon, trackLats, trackLons, 0);
    }

    /**
     * Render the current map view to an ARGB pixel array, with optional route overlay.
     * <p>
     * Convenience overload that calls {@link #renderWithRouteAndPois(int, int, double,
     * double, double, double, double, double[], double[], double[], double[], double, double, double[], double[], int)}
     * with no track, favorite, or selected-search markers.
     *
     * @param width        viewport width in pixels
     * @param height       viewport height in pixels
     * @param lat          center latitude in degrees
     * @param lon          center longitude in degrees
     * @param angle        map rotation angle in radians (0 = north-up)
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param routeLats    array of route waypoint latitudes, or null for no route
     * @param routeLons    array of route waypoint longitudes, or null for no route
     * @return int[] ARGB pixel data, or null if not initialised or invalid params
     */
    public int[] renderWithRoute(int width, int height,
                                 double lat, double lon,
                                 double angle,
                                 double magnification,
                                 double[] routeLats,
                                 double[] routeLons) {
        return renderWithRouteAndPois(width, height, lat, lon, angle, magnification,
                                      routeLats, routeLons,
                                      null, null,
                                      Double.NaN, Double.NaN,
                                      null, null);
    }

    /**
     * Set or hide the GPS location marker that is drawn on top of the map during
     * the next render. The marker is rendered in the same native pass as the map,
     * so it always uses the exact same projection and cannot drift relative to the
     * road. Call with {@code Double.NaN} for latitude to hide the marker.
     *
     * @param lat     marker latitude in degrees, or NaN to hide
     * @param lon     marker longitude in degrees
     * @param bearing marker bearing in degrees, 0 = north, clockwise, or -1 if unknown
     * @param accuracy horizontal accuracy in meters, or -1/NaN if unknown
     */
    public native void setGpsMarker(double lat, double lon, double bearing, double accuracy);

    /**
     * Project a geographic coordinate to screen pixels for the given map view.
     *
     * @param width      viewport width in pixels
     * @param height     viewport height in pixels
     * @param centerLat  map center latitude in degrees
     * @param centerLon  map center longitude in degrees
     * @param magnification magnification scale factor (2^zoom level, 1 = world, fractional values supported)
     * @param dpi        physical dots-per-inch of the display
     * @param angle      map rotation angle in radians (0 = north-up)
     * @param lat        latitude to project
     * @param lon        longitude to project
     * @return double[]{x, y} in viewport pixel coordinates, or null if invalid/outside
     */
    public native double[] projectToPixel(int width, int height,
                                          double centerLat, double centerLon,
                                          double magnification, double dpi,
                                          double angle,
                                          double lat, double lon);

    /**
     * Render the artwork the active stylesheet gives a single object type, into a
     * square, without a map frame.
     * <p>
     * The type's icon style comes from the active stylesheet, resolved through
     * the stylesheet's own selectors with no object loaded. A type whose rule
     * selects on a tag value (a religion, a brand) therefore has no artwork and
     * yields null rather than an invented icon. The call needs no position, no
     * viewport and no projection of the caller's: it uses a projection of its
     * own. {@link #setPreferSymbolIcons(boolean)} decides between the entry's
     * vector symbol and its raster icon, on the same terms as a map render.
     * <p>
     * One element per pixel: the word {@code 0xAARRGGBB} with straight, not
     * premultiplied, channels, index {@code y * sizePx + x} for the pixel at
     * {@code (x, y)} — the layout {@link #renderWithRouteAndPois} returns. The
     * artwork is centred in the square and scaled to fit it, and a pixel nothing
     * was painted into is fully transparent.
     *
     * @param objectType name of the type in the loaded type configuration, e.g.
     *                   {@code "amenity_parking"}; the name must be known to it
     * @param sizePx     width and height of the square in pixels, from 1 to 512
     * @return {@code sizePx * sizePx} pixels in {@code 0xAARRGGBB} layout, or
     *         null when the type has no artwork, when its artwork cannot be
     *         produced, or when the request is unusable
     */
    public native int[] renderTypeIcon(String objectType, int sizePx);

    // ---- Favorite Locations ----

    /**
     * Load favorite locations from a JSON file.
     *
     * @param filePath absolute path to the favorites JSON file
     * @return true if loaded successfully, false on parse error
     */
    public native boolean loadFavoriteLocations(String filePath);

    /**
     * Save favorite location groups to a JSON file.
     *
     * @param filePath absolute path to the favorites JSON file
     * @param groups   array of groups to persist
     * @return true if saved successfully, false on write error
     */
    public native boolean saveFavoriteLocations(String filePath, FavoriteLocationGroup[] groups);

    /**
     * Return all loaded favorite location groups.
     *
     * @return array of groups, or empty array if none loaded
     */
    public native FavoriteLocationGroup[] getFavoriteGroups();

    /**
     * Add a new empty group.
     *
     * @param name group name (must be unique)
     * @return true if added, false if name already exists
     */
    public native boolean addGroup(String name);

    /**
     * Delete a group and all its favorites.
     *
     * @param name group name
     * @return true if deleted, false if not found
     */
    public native boolean deleteGroup(String name);

    /**
     * Rename a group.
     *
     * @param oldName current group name
     * @param newName new group name (must be unique)
     * @return true if renamed, false if oldName not found or newName already exists
     */
    public native boolean renameGroup(String oldName, String newName);

    /**
     * Add a favorite to a group.
     *
     * @param groupName group name
     * @param favName   favorite name (must be unique within group)
     * @param lat       latitude in degrees
     * @param lon       longitude in degrees
     * @return true if added, false if group not found or duplicate name
     */
    public native boolean addFavorite(String groupName, String favName, double lat, double lon);

    /**
     * Delete a favorite from a group.
     *
     * @param groupName group name
     * @param favName   favorite name to delete
     * @return true if deleted, false if group or fav not found
     */
    public native boolean deleteFavorite(String groupName, String favName);

    /**
     * Rename a favorite within a group.
     *
     * @param groupName group name
     * @param oldName   current favorite name
     * @param newName   new favorite name (must be unique within group)
     * @return true if renamed, false if old not found or new name exists
     */
    public native boolean renameFavorite(String groupName, String oldName, String newName);

    /**
     * Move a favorite to another position within its group.
     *
     * The target index is 0-based and refers to the favorite list after the
     * favorite has been removed from its current position; an index outside the
     * list bounds is clamped to the first/last position, and a negative index
     * means the first position.
     *
     * @param groupName group name
     * @param favName   favorite name to move
     * @param newIndex  0-based target position within the group
     * @return true if moved (or already at that position), false if group or favorite not found
     */
    public native boolean moveFavorite(String groupName, String favName, int newIndex);

    /**
     * Move a group to another position in the group order.
     *
     * The target index is 0-based and refers to the group order after the group
     * has been removed from its current position; an index outside the order
     * bounds is clamped to the first/last position, and a negative index means
     * the first position. The order is what {@link #getFavoriteGroups()} returns.
     *
     * @param groupName group name
     * @param newIndex  0-based target position in the group order
     * @return true if moved (or already at that position), false if the group is not found
     */
    public native boolean moveGroup(String groupName, int newIndex);

    /**
     * Move a favorite from one group into another group.
     *
     * The target index is 0-based and refers to the destination group's favorite
     * list; an index outside that list bounds is clamped to the first/last
     * position, and a negative index means the first position. The favorite
     * keeps its coordinates, its attributes and its star. When the destination
     * group already holds a favorite of that name the move fails and both groups
     * are left unchanged.
     *
     * @param groupName       group the favorite currently belongs to
     * @param favName         favorite name to move
     * @param targetGroupName group to move the favorite into
     * @param newIndex        0-based target position in the destination group
     * @return true if moved, false if either group or the favorite is not found, or if the
     *         destination group already holds a favorite of that name
     */
    public native boolean moveFavoriteToGroup(String groupName, String favName,
                                              String targetGroupName, int newIndex);

    /**
     * Move a starred favorite to another position in the starred order.
     *
     * The starred order spans all groups. The target index is 0-based and refers
     * to that order after the favorite has been removed from its current
     * position; an index outside the order bounds is clamped to the first/last
     * position, and a negative index means the first position.
     *
     * @param groupName group name
     * @param favName   favorite name
     * @param newIndex  0-based target position in the starred order
     * @return true if moved (or already at that position), false if the group or the favorite is not
     *         found, or if the favorite is not starred
     */
    public native boolean moveStarredFavorite(String groupName, String favName, int newIndex);

    /**
     * Return the starred favorites in their order, spanning all groups.
     *
     * Each entry names the group that holds it. Only starred favorites appear.
     *
     * @return array of starred entries in their order, or an empty array if none are starred
     */
    public native StarredFavoriteLocation[] getStarredFavorites();

    /**
     * The format version of the loaded favorites file.
     *
     * @return the version found in the file, or -1 when no favorites file is loaded
     */
    public native int getFavoriteFileFormatVersion();

    /**
     * Whether the loaded favorites file carries a version this client can read
     * and write.
     *
     * <p>False means the file was written by a newer client: it is not read as
     * groups and every favorite changing call, including
     * {@link #saveFavoriteLocations(String, FavoriteLocationGroup[])}, reports
     * failure instead of overwriting it. This is how a caller tells "written by a
     * newer version" apart from "no favorites".</p>
     *
     * @return true if the loaded file can be read and written, false if the version is
     *         unsupported or no file is loaded
     */
    public native boolean isFavoriteFileFormatSupported();

    /**
     * Set or clear the starred flag on a favorite.
     *
     * @param groupName group name
     * @param favName   favorite name
     * @param starred   true to star, false to unstar
     * @return true if updated, false if group or fav not found
     */
    public native boolean setStarred(String groupName, String favName, boolean starred);

    /**
     * Check if a favorite is starred.
     *
     * @param groupName group name
     * @param favName   favorite name
     * @return true if starred, false otherwise
     */
    public native boolean isStarred(String groupName, String favName);

    /**
     * Set or clear the color of a group.
     * Color is a 6-character hex RGB string (e.g. "FF5733").
     * Pass empty string to clear.
     *
     * @param groupName group name
     * @param color     6-char hex RGB string, or empty to clear
     * @return true if set, false if group not found or invalid color
     */
    public native boolean setGroupColor(String groupName, String color);

    /**
     * Get the color of a group.
     *
     * @param groupName group name
     * @return color string (6 hex chars) or empty if no color or group not found
     */
    public native String getGroupColor(String groupName);

    // ---- Map Download ----

    /** Manager for downloading maps from providers. Created lazily. */
    private MapDownloadManager mapDownloadManager;

    /**
     * Get the {@link MapDownloadManager} for downloading maps from providers.
     *
     * @return the map download manager
     */
    public MapDownloadManager getMapDownloadManager() {
        if (mapDownloadManager == null) {
            mapDownloadManager = new MapDownloadManager(this);
        }
        return mapDownloadManager;
    }
}
