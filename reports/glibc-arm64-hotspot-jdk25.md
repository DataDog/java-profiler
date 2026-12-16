---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 16:09:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (1 unique values: 25-25 cores)</summary>

```
1797455148 25
1797455153 25
1797455158 25
1797455163 25
1797455168 25
1797455173 25
1797455178 25
1797455183 25
1797455188 25
1797455193 25
1797455198 25
1797455203 25
1797455208 25
1797455213 25
1797455218 25
1797455223 25
1797455228 25
1797455233 25
1797455239 25
1797455244 25
```
</details>

---

