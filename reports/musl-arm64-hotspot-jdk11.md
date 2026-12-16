---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 16:09:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 6 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 32-64 cores)</summary>

```
1797455101 32
1797455106 32
1797455111 32
1797455116 32
1797455121 32
1797455126 32
1797455131 32
1797455136 32
1797455141 32
1797455146 64
1797455151 64
1797455156 32
1797455161 32
1797455166 32
1797455171 32
1797455176 32
1797455181 32
1797455186 32
1797455191 32
1797455196 32
```
</details>

---

