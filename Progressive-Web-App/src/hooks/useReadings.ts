import { useState, useEffect, useCallback } from "react";
import { getReadings, getLastReading, getInsights } from "../services/api";
import { useSocket } from "./useSocket";

export const useReadings = (deviceId: string = "solar_01") => {
  const [readings, setReadings] = useState<any[]>([]);
  const [latest, setLatest] = useState<any | null>(null);
  const [insights, setInsights] = useState<any | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<Error | null>(null);
  const [socketConnected, setSocketConnected] = useState(false);

  const fetchData = useCallback(async () => {
    try {
      const [readingsData, latestData, insightsData] = await Promise.all([
        getReadings(deviceId, 200),
        getLastReading(deviceId),
        getInsights(deviceId),
      ]);
      setReadings(readingsData);
      setLatest(latestData);
      setInsights(insightsData);
      setError(null);
    } catch (err: any) {
      console.error("Error fetching readings:", err);
      setError(err);
    } finally {
      setLoading(false);
    }
  }, [deviceId]);

  useEffect(() => {
    fetchData();
    const interval = setInterval(fetchData, 15 * 60 * 1000); // 15 mins
    return () => clearInterval(interval);
  }, [fetchData]);

  const handleReading = useCallback((newReading: any) => {
    if (newReading && newReading.deviceId === deviceId) {
      setLatest(newReading);
      setReadings((prev) => {
        const exists = prev.some((r) => r.createdAt === newReading.createdAt);
        if (exists) return prev;
        const updated = [newReading, ...prev];
        return updated.slice(0, 200);
      });
    }
  }, [deviceId]);

  const handleAlert = useCallback((alertData: any) => {
    console.log("Socket alert received:", alertData);
  }, []);

  useSocket(handleReading, handleAlert, setSocketConnected);

  return {
    readings,
    latest,
    insights,
    loading,
    error,
    refetch: fetchData,
    socketConnected,
  };
};
