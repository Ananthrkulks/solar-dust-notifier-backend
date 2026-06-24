import axios from "axios";

const baseURL = import.meta.env.VITE_BACKEND_URL || "http://10.222.225.120:3001";

export const api = axios.create({
  baseURL,
});

export const getReadings = async (deviceId: string, limit: number = 200) => {
  const response = await api.get(`/api/readings`, {
    params: { deviceId, limit },
  });
  return response.data;
};

export const getLastReading = async (deviceId: string) => {
  const response = await api.get(`/api/readings/last`, {
    params: { deviceId },
  });
  return response.data;
};

export const getInsights = async (deviceId: string) => {
  const response = await api.get(`/api/analytics/insights`, {
    params: { deviceId },
  });
  return response.data;
};
