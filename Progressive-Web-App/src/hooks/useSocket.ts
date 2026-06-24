import { useEffect, useRef } from "react";
import { io, Socket } from "socket.io-client";

const socketUrl = import.meta.env.VITE_BACKEND_URL || "http://10.222.225.120:3001";

export const useSocket = (
  onReading: (reading: any) => void,
  onAlert: (alert: any) => void,
  onConnectChange?: (connected: boolean) => void
) => {
  const socketRef = useRef<Socket | null>(null);

  useEffect(() => {
    const socket = io(socketUrl, {
      transports: ["websocket", "polling"],
    });
    socketRef.current = socket;

    socket.on("connect", () => {
      if (onConnectChange) onConnectChange(true);
    });

    socket.on("disconnect", () => {
      if (onConnectChange) onConnectChange(false);
    });

    socket.on("reading", (data) => {
      onReading(data);
    });

    socket.on("alert", (data) => {
      onAlert(data);
    });

    return () => {
      socket.disconnect();
    };
  }, [onReading, onAlert, onConnectChange]);

  return socketRef.current;
};
